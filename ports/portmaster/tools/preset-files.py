#!/usr/bin/env python3
"""Graphics' presets written into copies of a profile's files, for runs on a device.

    preset-files.py [--no-msaa] <settings_table.c> <base dir> <out dir> [preset ...]

<base dir> holds a profile's DeusEx.ini and its engine folder's Settings.json
as the device has them (dx.sh profile portmaster maps fetches them). For each
preset named (default: every one of dxl_presets in the launcher's
src/core/settings_table.c), <out dir>/<id>/ gets the two files with the
preset's values put in as the Graphics page puts them (dxl_preset_apply): a
Settings.json member, or a DeusEx.ini key in the generation of sections the
engine reads (DXEngine's where the ini has [Engine.DXEngineAudioDevice], else
the original's: dxl_settings_engine_generation). --no-msaa holds
anti-aliasing at Off, as the launcher does where the GPU's multisampling is
broken (dxl_gpu_msaa_broken: PowerVR). <out dir>/base/ gets the files as they
are; <out dir>/sets.txt the sets in order, base first; each set's
changes.txt what it changed.

The values, the places and the codecs are read from settings_table.c and
engine_settings.c beside it, so a preset changed there is the preset written
here; a place this script does not know stops it.
"""
import json
import pathlib
import re
import shutil
import sys


def parse_table(table_path):
    src = table_path.read_text()
    es_src = (table_path.parent / "engine_settings.c").read_text()

    # Section macros of the ini places: name -> [(generation, section)]
    macros = {}
    for name, body in re.findall(r"#define (\w+)\(k, c\) (.*)", src):
        places = re.findall(r"(ENGINE_SYS|RETAIL_SYS)\(\"([\w.]+)\", k, c\)", body)
        if places:
            macros[name] = [("engine" if g == "ENGINE_SYS" else "retail", sec) for g, sec in places]

    # Settings.json members: DXL_ES_X -> (section, key, kind)
    sections = dict(re.findall(r"#define (\w+) \"(\w+)\"", es_src))
    members = {}
    for field, sec, key, kind in re.findall(r"\[(DXL_ES_\w+)\]\s*=\s*\{\s*(\w+),\s*\"(\w+)\",\s*(DXL_ES_\w+)", es_src):
        members[field] = (sections.get(sec, sec), key, kind)

    # Each setting's places: id -> [place]
    places = {}
    for sid, at in re.findall(r"\.id = \"([\w.]+)\".*?\.at = \{\s*(.*?)\s*\}", src, re.S):
        got = []
        for macro, args in re.findall(r"(\w+)\(([^()]*)\)", at):
            a = [x.strip() for x in args.split(",")]
            if macro == "JSON":
                got.append(("json", members[a[0]], 0))
            elif macro == "JSON_SCALED":
                got.append(("json", members[a[0]], float(a[1])))
            elif macro in macros:
                key = a[0].strip('"')
                for gen, sec in macros[macro]:
                    got.append(("ini", (gen, sec, key, a[1]), 0))
            else:
                got.append(("unknown", macro, 0))
        places[sid] = got

    # The presets: id -> [(setting, value)], in the table's order
    arrays = {}
    for name, body in re.findall(r"static const dxl_preset_value (\w+)\[\] = \{(.*?)\n\};", src, re.S):
        arrays[name] = re.findall(r"\{\s*\"([\w.]+)\",\s*\"([^\"]*)\"\s*\}", body)
    table = re.search(r"const dxl_preset dxl_presets\[\] = \{(.*?)\n\};", src, re.S)
    if not table:
        sys.exit("no dxl_presets in %s" % table_path)
    presets = {}
    for pid, array in re.findall(r"\{\s*\"([\w-]+)\",\s*\"[^\"]*\",\s*\"[^\"]*\",\s*(\w+)\s*\}", table.group(1)):
        presets[pid] = arrays[array]
    return places, presets


def json_value(kind, value, scale):
    if kind == "DXL_ES_BOOL":
        return value == "1"
    if kind == "DXL_ES_NUMBER":
        n = float(value) * (scale or 1)
        if abs(n - round(n)) < 1e-3:
            return int(round(n))
        return n
    return value


def ini_value(codec, value):
    if codec == "DXL_CODEC_BOOL":
        return "True" if value == "1" else "False"
    if codec == "DXL_CODEC_NOT":
        return "False" if value == "1" else "True"
    return value


def ini_set(lines, section, key, value):
    """Sets key in [section] (the first of that name), adding either where it
    is missing; returns the value it had or None."""
    nl = "\r\n" if lines and lines[0].endswith("\r\n") else "\n"
    start = None
    for i, line in enumerate(lines):
        s = line.strip()
        if s.startswith("["):
            if start is not None:
                end = i
                break
            if s[1:-1].lower() == section.lower():
                start = i + 1
    else:
        end = len(lines)
    if start is None:
        if lines and lines[-1].strip():
            lines.append(nl)
        lines += ["[%s]%s" % (section, nl), "%s=%s%s" % (key, value, nl)]
        return None
    last = start
    for i in range(start, end):
        k, eq, v = lines[i].partition("=")
        if eq and k.strip().lower() == key.lower():
            lines[i] = "%s=%s%s" % (k, value, nl)
            return v.strip()
        if lines[i].strip():
            last = i + 1
    lines.insert(last, "%s=%s%s" % (key, value, nl))
    return None


def main(argv):
    no_msaa = "--no-msaa" in argv
    args = [a for a in argv if a != "--no-msaa"]
    if len(args) < 3:
        sys.exit(__doc__)
    table, base, out = pathlib.Path(args[0]), pathlib.Path(args[1]), pathlib.Path(args[2])
    places, presets = parse_table(table)
    wanted = args[3:] or list(presets)
    for pid in wanted:
        if pid not in presets:
            sys.exit("no preset %s in %s (%s)" % (pid, table, ", ".join(presets)))

    ini_text = (base / "DeusEx.ini").read_text(encoding="latin-1")
    engine_gen = re.search(r"^\[Engine\.DXEngineAudioDevice\]\s*$\s*^\w+\s*=", ini_text, re.M | re.I) is not None
    live = "engine" if engine_gen else "retail"

    if out.exists():
        shutil.rmtree(out)
    (out / "base").mkdir(parents=True)
    shutil.copy2(base / "DeusEx.ini", out / "base" / "DeusEx.ini")
    shutil.copy2(base / "Settings.json", out / "base" / "Settings.json")
    (out / "base" / "changes.txt").write_text("the profile as it is\n")
    order = ["base"]

    for pid in wanted:
        js = json.loads((base / "Settings.json").read_text())
        lines = ini_text.splitlines(keepends=True)
        changes = []
        for sid, value in presets[pid]:
            if no_msaa and sid == "graphics.antialias":
                value = "Off"
            for kind, where, scale in places.get(sid, [("unknown", sid, 0)]):
                if kind == "json":
                    sec, key, vkind = where
                    v = json_value(vkind, value, scale)
                    was = js.setdefault(sec, {}).get(key)
                    js[sec][key] = v
                    changes.append("%s.%s: %s -> %s" % (sec, key, json.dumps(was), json.dumps(v)))
                elif kind == "ini":
                    gen, sec, key, codec = where
                    if gen != live:
                        continue
                    v = ini_value(codec, value)
                    was = ini_set(lines, sec, key, v)
                    changes.append("[%s] %s: %s -> %s" % (sec, key, was, v))
                else:
                    sys.exit("preset %s: %s is kept where this script does not write (%s)" % (pid, sid, where))
        d = out / pid
        d.mkdir()
        (d / "Settings.json").write_text(json.dumps(js, indent=2) + "\n")
        (d / "DeusEx.ini").write_text("".join(lines), encoding="latin-1")
        (d / "changes.txt").write_text("\n".join(changes) + "\n")
        order.append(pid)
    (out / "sets.txt").write_text("\n".join(order) + "\n")
    print("sets (%s generation%s): %s" % (live, ", anti-aliasing held at Off" if no_msaa else "", " ".join(order)))


if __name__ == "__main__":
    main(sys.argv[1:])
