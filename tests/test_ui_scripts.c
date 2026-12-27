/* The window through its own loop, headless (SDL's offscreen): a script of
 * input a run (screens/uiscript.h, the scripts in tests/ui/), with the
 * stub engine (stub_engine.c) in the engine's place, the launcher in a
 * scratch app folder (its two programs, the source's data/), its profile
 * made from the install in gamefiles/, or a stand-in where it has none
 * (stand_in), in a scratch home. Then what each run changed, read back
 * from the profile's files and the launcher's log. Never skipped. Nothing
 * is written but the scratch folders. */
#define _GNU_SOURCE
#include "test.h"
#include <stdint.h>
#include "ends.h"
#include "core/engine_settings.h"
#include "core/ini.h"
#include "core/json.h"
#include "core/keys.h"
#include "core/paths.h"
#include "core/bindings.h"
#include "core/profile.h"
#include "core/settings.h"
#include "core/xdg.h"

#include "inno_writer.h"
#include "upkg_writer.h"

#include <arpa/inet.h>
#include <math.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdarg.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static char app[256], home[256];
/* The game the scripts play: gamefiles/'s install, or where it has none
 * (CI's runners) a stand-in made of tests/fixtures/install/ (stand_in). */
static char game[600];
/* 1 for the stand-in: no art, no music, Home's checks of them its own. */
static int standing_in;

static int sh(const char *fmt, ...) {
    char cmd[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(cmd, sizeof cmd, fmt, ap);
    va_end(ap);
    int rc = system(cmd);
    return WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
}

/* A home with nothing in it but the profile, made from the install. */
static int fresh_home(void) {
    sh("rm -rf '%s' && mkdir -p '%s'", home, home);
    return sh("DXL_HOME='%s' '%s/deusex-launcher' --game='%s' --import >>'%s/out.txt' 2>&1", home, app, game,
              home);
}

/* SDL's controllers those of the scripts' virtual ones' makes and models
 * alone (uiscript.c's): a pad of another plugged into the machine moves
 * nothing of a run, though a real one of those models would. Their input
 * reaches the window as it waits behind another one too: SDL drops a pad's
 * for a window without the focus, which one on a desktop someone uses may
 * not have. */
#define OUR_PADS "SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT=0x045e/0x0b12,0x054c/0x0ce6,0x057e/0x2009,0x1234/0x5678,0x1209/0xd0d1 " \
                 "SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1 " QUIET
/* The window's sound to SDL's dummy output: the title music and the menu's
 * sounds played, as a player's would be, and none of it heard on the
 * desktop the runs share. */
#define QUIET "SDL_AUDIO_DRIVER=dummy"

/* The launcher on the script, the stub doing mode; its exit code. */
static int launch_with(const char *script, const char *mode, const char *env) {
    return sh("DXL_HOME='%s' DXL_ENGINE='%s' DXL_STUB=%s DXL_STUB_MS=300 %s %s DXL_UI_SCRIPT='%s/%s' "
              "'%s/deusex-launcher' >>'%s/out.txt' 2>&1",
              home, DXL_STUB_ENGINE, mode, OUR_PADS, env, DXL_UI_SCRIPTS, script, app, home);
}

static int launch(const char *script, const char *mode) { return launch_with(script, mode, ""); }

/* The launcher on script in the background, the stub ready; then, once
 * the script has run its line marker (its log's "ui script: <marker>"), a
 * second start with words, as a player's comes while the window is up. 0
 * when both ended 0. */
static int launch_then(const char *script, const char *marker, const char *words) {
    return sh("DXL_HOME='%s' DXL_ENGINE='%s' DXL_STUB=ready %s DXL_UI_SCRIPT='%s/%s' '%s/deusex-launcher' "
              ">>'%s/out.txt' 2>&1 & first=$!; i=0; "
              "until grep -qF 'ui script: %s' '%s/out.txt' || [ $i -ge 600 ]; do sleep 0.1; i=$((i + 1)); done; "
              "DXL_HOME='%s' %s '%s/deusex-launcher' %s >>'%s/out.txt' 2>&1; second=$?; "
              "wait $first; first=$?; [ $first -eq 0 ] && [ $second -eq 0 ]",
              home, DXL_STUB_ENGINE, OUR_PADS, DXL_UI_SCRIPTS, script, app, home, marker, home, home, OUR_PADS, app,
              words, home);
}

static char *home_file(const char *rel) {
    size_t n = strlen(home) + strlen(rel) + 2;
    char *p = malloc(n);
    snprintf(p, n, "%s/%s", home, rel);
    return p;
}

static char *read_home(const char *rel) {
    char *p = home_file(rel);
    size_t len = 0;
    char *text = slurp(p, &len);
    free(p);
    return text ? text : dxl_xstrdup("");
}

static int count(const char *text, const char *what) {
    int n = 0;
    for (const char *p = text; (p = strstr(p, what)); p += strlen(what)) n++;
    return n;
}

/* Each script run since the home was made ran to its end: its end mark
 * (screens/uiscript.h) as many times as a script was read, and no line of
 * one failed. */
static void script_ok(void) {
    char *out = read_home("out.txt"), *log = read_home("state/dxlauncher/launcher.log");
    int scripts = count(out, "ui script " DXL_UI_SCRIPTS "/"), ended = count(out, "ui script: done\n");
    if (strstr(out, "ui script: FAILED") || ended != scripts) fprintf(stderr, "%s", out);
    CHECK(strstr(out, "ui script: FAILED") == NULL);
    CHECK(strstr(log, "ui script: FAILED") == NULL);
    CHECK(scripts > 0);
    CHECK_INT(ended, scripts);
    /* each script's window opened and drew, headless or not */
    CHECK(count(out, "] window: ") >= scripts);
    free(out);
    free(log);
}

/* The nth line holding what, or "". */
static void line_with(const char *text, const char *what, int nth, char *out, size_t size) {
    out[0] = '\0';
    const char *p = text;
    for (int i = 0; (p = strstr(p, what)); i++, p += strlen(what)) {
        if (i < nth) continue;
        const char *e = strchr(p, '\n');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        if (n >= size) n = size - 1;
        memcpy(out, p, n);
        out[n] = '\0';
        return;
    }
}

typedef struct {
    dxl_profile p;
    dxl_xdg x;
    dxl_ini *sys, *usr;
    dxl_engine_settings *es;
} profile_files;

static void open_files(profile_files *f) {
    setenv("DXL_HOME", home, 1);
    dxl_xdg_open(&f->x, NULL);
    dxl_profile_open(&f->p, &f->x, "default", NULL);
    f->sys = dxl_ini_load(f->p.system_ini, NULL);
    f->usr = dxl_ini_load(f->p.user_ini, NULL);
    char *json = dxl_path_join(f->p.engine_dir, "Settings.json");
    char *def = dxl_path_join(DXL_DATA, "engine-settings.json.default");
    f->es = dxl_es_open(json, def);
    free(json);
    free(def);
    unsetenv("DXL_HOME");
}

static void close_files(profile_files *f) {
    dxl_ini_free(f->sys);
    dxl_ini_free(f->usr);
    dxl_es_free(f->es);
    dxl_profile_free(&f->p);
    dxl_xdg_free(&f->x);
}

/* The first Paths= line, the mod's: dxl_ini_get gives the last, the value
 * the engine reads for a key given once. */
static const char *first_path(const dxl_ini *sys) {
    const char *v[1];
    return sys && dxl_ini_get_all(sys, "Core.System", "Paths", v, 1) ? v[0] : NULL;
}

static const char *value(const dxl_ini *ini, const char *section, const char *key) {
    const char *v = ini ? dxl_ini_get(ini, section, key) : NULL;
    return v ? v : "";
}

/* A row of each kind on each page, changed through the window, is in its
 * file as its reader takes it; the next run's words went on the run's
 * command line. */
static void test_settings_roundtrip(void) {
    CHECK_INT(fresh_home(), 0);
    profile_files a, b;
    open_files(&a);
    CHECK(a.sys && a.usr);
    if (!a.sys || !a.usr) return;
    char was_aa[32], was_theme[64], was_c[128], crouch[32] = "";
    snprintf(was_c, sizeof was_c, "%s", value(a.usr, "Engine.Input", "C"));
    const char *keys[2];
    if (dxl_keys_bound(a.usr, "Duck", keys, 2) > 0) snprintf(crouch, sizeof crouch, "%s", keys[0]);
    snprintf(was_aa, sizeof was_aa, "%s", dxl_es_choice(a.es, DXL_ES_ANTIALIAS));
    snprintf(was_theme, sizeof was_theme, "%s", value(a.usr, "DeusEx.DeusExPlayer", "MenuThemeName"));
    /* A value outside its slider's range, as the game's console or a hand
     * sets one: shown on Keyboard & mouse, and kept as it is. */
    dxl_ini_set(a.usr, "Engine.PlayerPawn", "MouseSensitivity", "15");
    CHECK_INT(dxl_ini_save(a.usr, a.p.user_ini, NULL), 0);
    /* The original's software renderer in the ini, and no Settings.json:
     * the engine's choice, which the page shows, and no Type written. */
    CHECK(!dxl_path_exists(dxl_es_path(a.es)));
    dxl_ini_set(a.sys, "Engine.Engine", "GameRenderDevice", "SoftDrv.SoftwareRenderDevice");
    CHECK_INT(dxl_ini_save(a.sys, a.p.system_ini, NULL), 0);

    /* A profile whose ini asks for a window: the run is full screen all the same. */
    dxl_ini_set(a.sys, "Engine.DXEngineClient", "StartupFullscreen", "False");
    CHECK_INT(dxl_ini_save(a.sys, a.p.system_ini, NULL), 0);

    CHECK_INT(launch("settings_roundtrip.script", "ready"), 0);
    script_ok();
    open_files(&b);
    CHECK(b.sys && b.usr);
    if (!b.sys || !b.usr) {
        close_files(&a);
        return;
    }

    /* Display: full screen for the run, whatever the ini said. */
    CHECK_INT(dxl_ini_get_bool(b.sys, "Engine.DXEngineClient", "StartupFullscreen", -1), 1);
    double fov = atof(value(a.usr, "Engine.PlayerPawn", "DesiredFOV")) + 5;
    if (fov > 120) fov = 120;
    CHECK(atof(value(b.usr, "Engine.PlayerPawn", "DesiredFOV")) == fov);
    CHECK(atof(value(b.usr, "Engine.PlayerPawn", "DefaultFOV")) == fov);
    /* Graphics: Settings.json made, with no renderer named. */
    CHECK(strcmp(dxl_es_choice(b.es, DXL_ES_ANTIALIAS), was_aa) != 0);
    dxl_json *json = dxl_json_load(dxl_es_path(b.es), NULL);
    CHECK(json != NULL);
    CHECK_STR(dxl_json_get_string(dxl_json_get(json, "RenderDevice"), "Type", "none"), "none");
    dxl_json_free(json);
    /* Audio: two steps of 0.02 down, as a byte. */
    double music = atoi(value(a.sys, "Engine.DXEngineAudioDevice", "MusicVolume")) / 255.0 - 0.04;
    if (music < 0) music = 0;
    char want[16];
    snprintf(want, sizeof want, "%ld", lround(music * 255));
    CHECK_STR(value(b.sys, "Engine.DXEngineAudioDevice", "MusicVolume"), want);
    /* Keyboard: the mouse's sensitivity as it was, untouched; J for Jump,
     * in its second slot, the key there before let go; C for Jump as well,
     * in its first, Space let go; Crouch's first key gone. */
    CHECK_STR(value(b.usr, "Engine.PlayerPawn", "MouseSensitivity"), "15");
    CHECK_STR(value(b.usr, "Engine.Input", "J"), "Jump");
    CHECK_STR(value(b.usr, "Engine.Input", "Insert"), "");
    CHECK_STR(value(b.usr, "Engine.Input", "Space"), "");
    char both[160];
    snprintf(both, sizeof both, "%s|Jump", was_c);
    CHECK_STR(value(b.usr, "Engine.Input", "C"), both);
    CHECK(crouch[0] != 0);
    if (crouch[0]) CHECK_STR(value(b.usr, "Engine.Input", crouch), "");
    /* Gameplay & HUD. */
    CHECK_INT(dxl_ini_get_bool(b.usr, "DeusEx.DeusExPlayer", "bSubtitles", -1),
              !dxl_ini_get_bool(a.usr, "DeusEx.DeusExPlayer", "bSubtitles", -1));
    CHECK(strcmp(value(b.usr, "DeusEx.DeusExPlayer", "MenuThemeName"), was_theme) != 0);
    /* Multiplayer. */
    CHECK_STR(value(b.usr, "DefaultPlayer", "Name"), "JC(Denton)");
    /* Launcher: the next run's words, on that run's command line. */
    char *log = read_home("state/dxlauncher/launcher.log");
    /* The window wore the menu theme chosen, the install's colours of it
     * (DeusExUI.u's, which the stand-in has not: there the theme kept in
     * User.ini alone, above). */
    if (!standing_in) {
        char worn[160];
        snprintf(worn, sizeof worn, "theme: %s\n", value(b.usr, "DeusEx.DeusExPlayer", "MenuThemeName"));
        CHECK(strstr(log, worn) != NULL);
    }
    char line[2048];
    line_with(log, "starting the game:", 0, line, sizeof line);
    CHECK(strstr(line, "-nohard") != NULL);
    CHECK(strstr(line, "-noddraw") == NULL);
    CHECK(strstr(log, "full screen: the device shows nothing else") != NULL);
    CHECK(strstr(log, "the game ended: 0, cleanly") != NULL);
    free(log);
    close_files(&a);
    close_files(&b);
}

/* Settings.json edited by hand, then Settings opened and left, nothing
 * changed: one the engine refuses -- a comma before a close -- kept beside
 * the new one, and said. Which files the reader refuses is
 * test_engine_settings' and test_json's; this, the page's keeping it. */
static void test_settings_kept(void) {
    static const char *const files[] = {
        "{\"RenderDevice\": {\"Antialias\": \"MSAA2x\",}}\n",
    };
    for (int i = 0; i < 1; i++) {
        CHECK_INT(fresh_home(), 0);
        profile_files a, b;
        open_files(&a);
        char *json = dxl_xstrdup(dxl_es_path(a.es)), kept[600];
        snprintf(kept, sizeof kept, "%s" DXL_ES_KEPT, json);
        close_files(&a);
        char *dir = dxl_path_dirname(json);
        dxl_path_mkdirs(dir);
        free(dir);
        FILE *f = fopen(json, "wb");
        CHECK(f != NULL);
        if (f) {
            fputs(files[i], f);
            fclose(f);
        }
        CHECK_INT(launch("settings_kept.script", "ready"), 0);
        script_ok();
        open_files(&b);
        char *log = read_home("state/dxlauncher/launcher.log");
        char *was = slurp(kept, NULL);
        CHECK_STR(was, files[i]);
        CHECK(strstr(log, "could not be read (JSON: ") != NULL);
        CHECK_INT(dxl_es_was_corrupt(b.es), 0);
        free(was);
        free(log);
        free(json);
        close_files(&b);
    }
}

/* After a crash: Recovery, its log page, the next run on the software
 * renderer, another renderer; Play; the window's words on that run alone.
 * Quit after the second crash: the launcher's exit that game's status. */
static void test_recovery(void) {
    CHECK_INT(fresh_home(), 0);
    profile_files a, b;
    open_files(&a);
    char was[32];
    snprintf(was, sizeof was, "%s", dxl_es_choice(a.es, DXL_ES_RENDER_TYPE));
    /* The probe answered as a machine of Vulkan and OpenGL ES, whatever
     * this one has: Another renderer... has a second to offer everywhere. */
    char cli[300], real[310];
    snprintf(cli, sizeof cli, "%s/dxl-cli", app);
    snprintf(real, sizeof real, "%s/dxl-cli.real", app);
    CHECK_INT(rename(cli, real), 0);
    FILE *f = fopen(cli, "w");
    CHECK(f != NULL);
    if (f) {
        fprintf(f, "#!/bin/sh\n"
                   "case \" $* \" in *\" --probe \"*)\n"
                   "    printf '[Probe]\\nProbed=True\\nVulkan=True\\nGLES=True\\nGL=False\\n'\n"
                   "    exit 0 ;;\n"
                   "esac\n"
                   "exec '%s' \"$@\"\n",
                real);
        fclose(f);
        chmod(cli, 0755);
    }
    CHECK_INT(launch("recovery.script", "crash"), END_CRASH_STATUS);
    rename(real, cli);
    script_ok();
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK_INT(count(log, "starting the game:"), 2);
    char first[2048], second[2048];
    line_with(log, "starting the game:", 0, first, sizeof first);
    line_with(log, "starting the game:", 1, second, sizeof second);
    CHECK(strstr(first, "-nohard") == NULL);
    CHECK(strstr(second, "-nohard") != NULL);
    CHECK(strstr(second, "-noddraw") == NULL);
    /* Another renderer chosen, the one after the first offered, and
     * written as the next run's. */
    open_files(&b);
    char chose[256];
    line_with(log, "renderer: ", 0, chose, sizeof chose);
    CHECK(chose[0] != 0);
    char want[64];
    snprintf(want, sizeof want, "renderer: %s ", dxl_es_choice(b.es, DXL_ES_RENDER_TYPE));
    CHECK(strncmp(chose, want, strlen(want)) == 0);
    CHECK(strcmp(dxl_es_choice(b.es, DXL_ES_RENDER_TYPE), was) != 0);
    free(log);
    close_files(&a);
    close_files(&b);
}

/* The Controller page: three buttons bound from it, two found by pressing
 * or pulling them; a pad mapped by the wizard its confirm opened, and a
 * controller SDL had no mapping for, kept and handed to the engine. */
static void test_remap_pad(void) {
    CHECK_INT(fresh_home(), 0);
    /* The game never ready, Recovery quit: a stop at a screen, 1. */
    CHECK_INT(launch_with("remap_pad.script", "env", "DXL_STUB_ENV=SDL_GAMECONTROLLERCONFIG"), 1);
    script_ok();
    profile_files b;
    open_files(&b);
    CHECK_STR(value(b.usr, "Engine.Input", "Joy1"), "QuickSave");
    CHECK_STR(value(b.usr, "Engine.Input", "Joy4"), "QuickLoad");
    CHECK_STR(value(b.usr, "Engine.Input", "Joy12"), "ToggleScope");
    char *db = read_home("data/dxlauncher/gamecontrollerdb.txt");
    /* The confirm that opened it not taken for the first step. */
    CHECK(strstr(db, ",Xbox Series X Controller,a:b2,platform:Linux,") != NULL);
    /* The trigger resting at the top its whole axis, turned; the d-pad's up
     * once. */
    const char *raw = ",A pad of no maker,a:b0,b:b1,x:b2,y:b3,dpup:h0.1,dpdown:h0.4,lefttrigger:a2~,platform:Linux,";
    CHECK(strstr(db, raw) != NULL);
    free(db);
    /* What the engine was started with: each, and its copy for an older SDL2. */
    char *run = read_home("state/dxlauncher/profiles/default/logs/last-run.log");
    CHECK(strstr(run, raw) != NULL);
    CHECK(strstr(run, "lefttrigger:a2~,platform:Linux,crc:") != NULL);
    free(run);
    close_files(&b);
}

/* The mapping wizard from the controller alone (bugs.md LUI.6): a step
 * skipped and gone back to, the sticks skipped, all by face buttons held,
 * the mapping kept; then another cancelled so, nothing more kept. */
static void test_padwizard_pad_only(void) {
    CHECK_INT(fresh_home(), 0);
    CHECK_INT(launch("padwizard_pad_only.script", "ready"), 0);
    script_ok();
    char *db = read_home("data/dxlauncher/gamecontrollerdb.txt");
    CHECK(db && strstr(db, ",A pad of no maker,a:b0,b:b1,x:b2,y:b3,back:b8,guide:b10,start:b9,leftstick:b11,"
                           "rightstick:b12,leftshoulder:b4,rightshoulder:b5,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,"
                           "dpright:h0.2,lefttrigger:b6,righttrigger:b7,platform:Linux,") != NULL);
    free(db);
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK_INT(count(log, "pad wizard: the controller's Skip"), 5);
    CHECK_INT(count(log, "pad wizard: the controller's Back"), 1);
    CHECK_INT(count(log, "pad wizard: the controller's Cancel"), 1);
    CHECK_INT(count(log, "pad wizard: put back"), 1);
    free(log);
}

/* The controller's test: the pad drove the model alone till its back was
 * held -- Start played nothing, the back let go of left nothing -- and Esc
 * ended it again; tried twice, done twice. */
static void test_pad_test(void) {
    CHECK_INT(fresh_home(), 0);
    CHECK_INT(launch("pad_test.script", "ready"), 0);
    script_ok();
    char *log = read_home("state/dxlauncher/launcher.log");
    /* Home wore the install's art on the way, its music and sounds with it;
     * the stand-in has none, and Home says so. */
    if (!standing_in) {
        CHECK(strstr(log, "art: the logo and the main menu's buttons from") != NULL);
        CHECK(strstr(log, "sound: the title music and 6 menu sounds") != NULL);
    } else {
        CHECK(strstr(log, "art: no logo, no buttons from") != NULL);
        CHECK(strstr(log, "sound: no title music") != NULL);
    }
    CHECK_INT(count(log, "pad test: Xbox Series X Controller"), 2);
    CHECK_INT(count(log, "pad test: done"), 2);
    CHECK(strstr(log, "starting the game") == NULL);
    free(log);
}

/* Engines in the scratch home: glibc, one the loader refuses for a glibc
 * newer than this system's; good, the stub as DXEngine. */
static void engines(void) {
    sh("mkdir -p '%s/engines/glibc' '%s/engines/good' && cp '%s' '%s/engines/good/DXEngine'", home, home,
       DXL_STUB_ENGINE, home);
    char *script = home_file("engines/glibc/DXEngine");
    FILE *f = fopen(script, "w");
    if (f) {
        fputs("#!/bin/sh\necho \"$0: /lib64/libm.so.6: version \\`GLIBC_2.99' not found (required by $0)\" >&2\n"
              "exit 127\n", f);
        fclose(f);
    }
    chmod(script, 0755);
    free(script);
}

/* An engine this system cannot start, launcher.ini's, no DXL_ENGINE: Home
 * said why and offered the fix; another taken by the browser, after one
 * more refused; the game's folder chosen again from Settings; the
 * launcher's own engine again. */
static void test_engine_and_game(void) {
    CHECK_INT(fresh_home(), 0);
    engines();
    char *ini = home_file("config/dxlauncher/launcher.ini");
    dxl_ini *li = dxl_ini_load(ini, NULL);
    CHECK(li != NULL);
    if (!li) return;
    char *glibc = home_file("engines/glibc/DXEngine"), *good = home_file("engines/good/DXEngine");
    dxl_ini_set(li, "Launcher", "Engine", glibc);
    dxl_ini_save(li, ini, NULL);
    dxl_ini_free(li);
    CHECK_INT(sh("DXL_HOME='%s' %s DXL_UI_SCRIPT='%s/engine_and_game.script' '%s/deusex-launcher' >>'%s/out.txt' 2>&1",
                 home, OUR_PADS, DXL_UI_SCRIPTS, app, home),
              0);
    script_ok();
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "does not start here: it needs glibc 2.99") != NULL);
    CHECK_INT(count(log, "engine refused:"), 1);
    char line[2048];
    snprintf(line, sizeof line, "engine: %s", good);
    CHECK(strstr(log, line) != NULL);
    CHECK(strstr(log, "profile default: install") != NULL);
    CHECK(strstr(log, "engine: the launcher's own") != NULL);
    free(log);
    li = dxl_ini_load(ini, NULL);
    CHECK(li && dxl_ini_get(li, "Launcher", "Engine") == NULL);
    dxl_ini_free(li);
    free(ini);
    free(glibc);
    free(good);
}

/* An engine this system cannot start, DXL_ENGINE's: at a start that finds
 * Running.ini, Recovery says why and its play key starts nothing; at
 * -changevideo's Graphics, Play is off. No game started, and the launcher
 * ends 0, not 4 with the reason on stderr alone. */
static void test_play_refused(void) {
    CHECK_INT(fresh_home(), 0);
    engines();
    char *glibc = home_file("engines/glibc/DXEngine");
    char *running = home_file("state/dxlauncher/profiles/default/Running.ini");
    CHECK_INT(sh("mkdir -p \"$(dirname '%s')\" && : >'%s'", running, running), 0);
    /* A crash's Running.ini comes after a run, which raised FirstRun to 1100
     * (run.c's commit): the import's is the install's, 0 where the game has
     * never run -- Steam ships its DeusEx.ini as Default.ini -- and below
     * 400 the first-time branch would come before Recovery. */
    profile_files f;
    open_files(&f);
    CHECK(f.sys != NULL);
    if (f.sys) {
        dxl_ini_set(f.sys, "FirstRun", "FirstRun", "1100");
        CHECK_INT(dxl_ini_save(f.sys, f.p.system_ini, NULL), 0);
    }
    close_files(&f);
    char env[700];
    snprintf(env, sizeof env, "DXL_ENGINE='%s'", glibc);
    CHECK_INT(launch_with("recovery_engine.script", "ready", env), 0);
    script_ok();
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "does not start here: it needs glibc 2.99") != NULL);
    CHECK(strstr(log, "starting the game") == NULL);
    free(log);
    /* Its Play off, not to be found: the script ends there. */
    CHECK_INT(sh("DXL_HOME='%s' %s %s DXL_UI_SCRIPT='%s/graphics_engine.script' '%s/deusex-launcher' -changevideo "
                 ">>'%s/out.txt' 2>&1",
                 home, OUR_PADS, env, DXL_UI_SCRIPTS, app, home),
              0);
    char *out = read_home("out.txt");
    CHECK(strstr(out, "ui script: FAILED: no Play on settings") != NULL);
    free(out);
    log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "starting the game") == NULL);
    free(log);
    free(running);
    free(glibc);
}

/* -changevideo's Graphics left for Home, Settings opened from there: its
 * Done goes Home, the game not started; then F5 on it plays. */
static void test_graphics_then_home(void) {
    CHECK_INT(fresh_home(), 0);
    /* FirstRun as a run leaves it: below 400 -changevideo is the first
     * time's branch, Home. */
    profile_files f;
    open_files(&f);
    CHECK(f.sys != NULL);
    if (f.sys) {
        dxl_ini_set(f.sys, "FirstRun", "FirstRun", "1100");
        CHECK_INT(dxl_ini_save(f.sys, f.p.system_ini, NULL), 0);
    }
    close_files(&f);
    CHECK_INT(sh("DXL_HOME='%s' DXL_ENGINE='%s' DXL_STUB=ready %s DXL_UI_SCRIPT='%s/graphics_then_home.script' "
                 "'%s/deusex-launcher' -changevideo >>'%s/out.txt' 2>&1",
                 home, DXL_STUB_ENGINE, OUR_PADS, DXL_UI_SCRIPTS, app, home),
              0);
    script_ok();
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "starting the game") == NULL);
    free(log);
    /* -changevideo's Graphics again, F5 its Play (bugs.md LUI.8). */
    CHECK_INT(sh("DXL_HOME='%s' DXL_ENGINE='%s' DXL_STUB=ready %s DXL_UI_SCRIPT='%s/graphics_play.script' "
                 "'%s/deusex-launcher' -changevideo >>'%s/out.txt' 2>&1",
                 home, DXL_STUB_ENGINE, OUR_PADS, DXL_UI_SCRIPTS, app, home),
              0);
    script_ok();
    log = read_home("state/dxlauncher/launcher.log");
    CHECK_INT(count(log, "starting the game:"), 1);
    free(log);
}

/* The Profiles page: a profile made, named after its name, used; a copy
 * renamed and deleted, its four folders gone; the first in use again. */
static void test_profiles(void) {
    CHECK_INT(fresh_home(), 0);
    CHECK_INT(launch("profiles.script", "ready"), 0);
    script_ok();
    char *made = read_home("config/dxlauncher/profiles/mod-test/profile.ini");
    CHECK(strstr(made, "Name=Mod test") != NULL);
    free(made);
    char *ini = read_home("config/dxlauncher/launcher.ini");
    CHECK(strstr(ini, "Profile=default") != NULL);
    free(ini);
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "profile mod-test made from") != NULL);
    CHECK(strstr(log, "profile deus-ex-copy: a copy of default's settings") != NULL);
    CHECK(strstr(log, "profile deus-ex-copy: named Copy") != NULL);
    CHECK(strstr(log, "profile deus-ex-copy: deleted") != NULL);
    CHECK(strstr(log, "named Wrong") == NULL);
    free(log);
    const char *folders[] = { "config/dxlauncher/profiles/deus-ex-copy", "data/dxlauncher/profiles/deus-ex-copy",
                              "state/dxlauncher/profiles/deus-ex-copy", "cache/dxlauncher/profiles/deus-ex-copy" };
    for (int i = 0; i < 4; i++) {
        char *gone = home_file(folders[i]);
        CHECK(access(gone, F_OK) != 0);
        free(gone);
    }
    char *trash = home_file("data/Trash");
    CHECK(access(trash, F_OK) != 0);
    free(trash);
}

/* A mod of its own made in the launcher's mods folder: its profile made
 * through Mods and Your profile, the one in use; its folders first in the
 * profile's paths, its own save copied. */
static void test_mods(void) {
    CHECK_INT(fresh_home(), 0);
    const char *files[][2] = {
        { "data/dxlauncher/mods/TestMod/System/TestMod.u", "pkg" },
        { "data/dxlauncher/mods/TestMod/System/TestMod.ini",
          "[URL]\r\nClass=TestMod.ModPlayer\r\n\r\n[Core.System]\r\nSavePath=..\\TestMod\\Save\r\n"
          "Paths=..\\TestMod\\System\\*.u\r\nPaths=..\\System\\*.u\r\nPaths=..\\Maps\\*.dx\r\n" },
        { "data/dxlauncher/mods/TestMod/System/TestModUser.ini", "[Engine.Input]\r\nF1=ModsOwn\r\n" },
        { "data/dxlauncher/mods/TestMod/Save/Save0001/SaveInfo.dxs", "a save" },
    };
    for (size_t i = 0; i < sizeof files / sizeof *files; i++) {
        char *path = home_file(files[i][0]), *dir = dxl_path_dirname(path);
        dxl_path_mkdirs(dir);
        FILE *f = fopen(path, "wb");
        if (f) {
            fputs(files[i][1], f);
            fclose(f);
        }
        free(dir);
        free(path);
    }
    CHECK_INT(launch("mods.script", "ready"), 0);
    script_ok();
    char *dir = home_file("data/dxlauncher/mods/TestMod"), *real = realpath(dir, NULL);
    char *made = read_home("config/dxlauncher/profiles/testmod/profile.ini"), want[1200];
    snprintf(want, sizeof want, "Mod=%s\n", real ? real : dir);
    CHECK(strstr(made, want) != NULL);
    CHECK(strstr(made, "Name=TestMod") != NULL);
    free(made);
    char *ini = read_home("config/dxlauncher/launcher.ini");
    CHECK(strstr(ini, "Profile=testmod") != NULL);
    free(ini);
    char *sys_path = home_file("config/dxlauncher/profiles/testmod/DeusEx.ini");
    dxl_ini *sys = dxl_ini_load(sys_path, NULL);
    snprintf(want, sizeof want, "%s/System/*.u", real ? real : dir);
    CHECK_STR(first_path(sys), want);
    CHECK_STR(value(sys, "URL", "Class"), "TestMod.ModPlayer");
    dxl_ini_free(sys);
    free(sys_path);
    char *save = home_file("data/dxlauncher/profiles/testmod/Save/Save0001/SaveInfo.dxs");
    CHECK(access(save, F_OK) == 0);
    free(save);
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "profile testmod made from") != NULL);
    CHECK(strstr(log, " and the mod ") != NULL);
    free(log);
    free(real);
    free(dir);
}

/* The engine that starts on a save, as DXEngine's --version says it. */
#define STARTS_ON_SAVES "DXL_STUB_FEATURES='userdir loadgame-url game-by-packages'"

/* The first run's command line holds want. */
static void started_with(const char *want) {
    char *log = read_home("state/dxlauncher/launcher.log");
    char line[2048];
    line_with(log, "starting the game:", 0, line, sizeof line);
    if (!strstr(line, want)) fprintf(stderr, "  no %s in: %s\n", want, line);
    CHECK(strstr(line, want) != NULL);
    free(log);
}

/* The profile's saves, as the game writes them, and no other: not the
 * install's, which the import copied, whatever it has (bugs.md LAPP.16).
 * Save0010 on Liberty Island, and with newer, a newer one in a lower
 * slot, Save0003. */
static void write_saves(int newer) {
    char *saves = home_file("data/dxlauncher/profiles/default/Save");
    CHECK_INT(sh("rm -rf '%s' && mkdir -p '%s'", saves, saves), 0);
    dxl_test_save island = { { 2026, 10, 14, 20, 47, 15 }, 10, "NYC - Liberty Island", "NYC - Liberty Island",
                             "01_NYC_UNATCOIsland", 452, 1 };
    CHECK_INT(dxl_test_write_save(saves, "Save0010", &island), 0);
    dxl_test_save park = { { 2026, 10, 16, 9, 0, 0 }, 3, "Battery Park", "NYC - Battery Park", "03_NYC_BatteryPark",
                           600, 1 };
    if (newer) CHECK_INT(dxl_test_write_save(saves, "Save0003", &park), 0);
    free(saves);
}

/* ---- a master and a server on this machine -------------------------- */

static int local_socket(int type, int *port) {
    int fd = socket(AF_INET, type, 0);
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t len = sizeof sa;
    if (fd < 0 || bind(fd, (struct sockaddr *)&sa, sizeof sa) != 0 || getsockname(fd, (struct sockaddr *)&sa, &len) != 0)
        return -1;
    *port = ntohs(sa.sin_port);
    return fd;
}

/* Waits up to 60 s for fd: 1 ready. */
static int ready(int fd) {
    struct pollfd p = { fd, POLLIN, 0 };
    return poll(&p, 1, 60000) == 1;
}

typedef struct {
    int master, server, server_port, master_port;
    int password;      /* the server asks for one */
    pthread_t mt, st;
} fakes;

/* The master: one look, the server listed. */
static void *fake_master(void *p) {
    fakes *f = p;
    if (!ready(f->master)) return NULL;
    int c = accept(f->master, NULL, NULL);
    if (c < 0) return NULL;
    send(c, "\\basic\\\\secure\\abcdef", 21, 0);
    char asked[512] = "";
    size_t len = 0;
    while (len < sizeof asked - 1 && !strstr(asked, "\\list\\") && ready(c)) {
        ssize_t n = recv(c, asked + len, sizeof asked - 1 - len, 0);
        if (n <= 0) break;
        len += (size_t)n;
        asked[len] = '\0';
    }
    char list[128];
    snprintf(list, sizeof list, "\\ip\\127.0.0.1:%d\\final\\", f->server_port);
    send(c, list, strlen(list), 0);
    close(c);
    return NULL;
}

/* The server: its status, whole, for each asking until a minute passes. */
static void *fake_server(void *p) {
    fakes *f = p;
    char query[256];
    while (ready(f->server)) {
        struct sockaddr_in from;
        socklen_t len = sizeof from;
        ssize_t n = recvfrom(f->server, query, sizeof query - 1, 0, (struct sockaddr *)&from, &len);
        if (n <= 0) break;
        char st[400];
        snprintf(st, sizeof st,
                 "\\gamename\\deusex\\gamever\\1100\\minnetver\\1100\\hostname\\Fake One\\hostport\\7790"
                 "\\mapname\\DXMP_Cathedral\\gametype\\DeathMatchGame\\numplayers\\0\\maxplayers\\8%s"
                 "\\final\\\\queryid\\1.1",
                 f->password ? "\\password\\True" : "");
        sendto(f->server, st, strlen(st), 0, (struct sockaddr *)&from, len);
    }
    return NULL;
}

/* The profile's master the one here. */
static void master_here(int port) {
    profile_files f;
    open_files(&f);
    char at[16];
    snprintf(at, sizeof at, "%d", port);
    dxl_ini_set(f.sys, "DeusEx.MenuScreenJoinGame", "MasterServerAddress", "127.0.0.1");
    dxl_ini_set(f.sys, "DeusEx.MenuScreenJoinGame", "MasterServerTCPPort", at);
    CHECK_INT(dxl_ini_save(f.sys, f.p.system_ini, NULL), 0);
    close_files(&f);
}

/* A master and its server here, the profile's master the one. */
static void fakes_start(fakes *f, int password) {
    memset(f, 0, sizeof *f);
    f->password = password;
    f->master = local_socket(SOCK_STREAM, &f->master_port);
    listen(f->master, 4);
    f->server = local_socket(SOCK_DGRAM, &f->server_port);
    master_here(f->master_port);
    pthread_create(&f->mt, NULL, fake_master, f);
    pthread_create(&f->st, NULL, fake_server, f);
}

static void fakes_stop(fakes *f) {
    shutdown(f->master, SHUT_RDWR);
    shutdown(f->server, SHUT_RDWR);
    pthread_join(f->mt, NULL);
    pthread_join(f->st, NULL);
    close(f->master);
    close(f->server);
}

/* Multiplayer's servers, a master's here: the one listed joined; an
 * address left half typed joining nothing, then typed and joined; a link's
 * server asked about and joined; a server's password typed and joined,
 * the engine's, not the log's. Each on the engine's command line as its
 * --url. */
static void test_multiplayer(void) {
    CHECK_INT(fresh_home(), 0);
    fakes f;
    fakes_start(&f, 0);
    CHECK_INT(launch("multiplayer.script", "ready"), 0);
    script_ok();
    started_with("--url=127.0.0.1:7790");
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "multiplayer: 1 server(s), 1 answered") != NULL);
    free(log);
    fakes_stop(&f);

    /* On a pad, Refresh reached from Sort by the d-pad: the look again. */
    CHECK_INT(fresh_home(), 0);
    fakes_start(&f, 0);
    CHECK_INT(launch("multiplayer_pad.script", "ready"), 0);
    script_ok();
    log = read_home("state/dxlauncher/launcher.log");
    CHECK_INT(count(log, "multiplayer: asking"), 2);
    free(log);
    fakes_stop(&f);

    CHECK_INT(fresh_home(), 0);
    master_here(1);   /* no master there: the address alone */
    CHECK_INT(launch("multiplayer_address.script", "ready"), 0);
    script_ok();
    started_with("--url=127.0.0.1:7999");
    log = read_home("state/dxlauncher/launcher.log");
    CHECK_INT(count(log, "starting the game:"), 1);
    free(log);

    CHECK_INT(fresh_home(), 0);
    master_here(1);
    CHECK_INT(sh("DXL_HOME='%s' DXL_ENGINE='%s' DXL_STUB=ready DXL_STUB_MS=300 %s DXL_UI_SCRIPT='%s/multiplayer_link.script' "
                 "'%s/deusex-launcher' 'deusex://127.0.0.1:7998/' >>'%s/out.txt' 2>&1",
                 home, DXL_STUB_ENGINE, OUR_PADS, DXL_UI_SCRIPTS, app, home),
              0);
    script_ok();
    started_with("--url=127.0.0.1:7998");

    /* A link handed over while a name is edited on Settings: the edit kept
     * first, then Multiplayer asks (bugs.md LUI.8). */
    CHECK_INT(fresh_home(), 0);
    master_here(1);
    CHECK_INT(launch_then("multiplayer_handover_edit.script", "type Waited", "'deusex://127.0.0.1:7997/'"), 0);
    script_ok();
    log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "a second start's command line: deusex://127.0.0.1:7997") != NULL);
    CHECK(strstr(log, "starting the game") == NULL);
    free(log);
    profile_files h;
    open_files(&h);
    CHECK_STR(value(h.usr, "DefaultPlayer", "Name"), "Waited");
    close_files(&h);

    CHECK_INT(fresh_home(), 0);
    fakes_start(&f, 1);
    CHECK_INT(launch_with("multiplayer_password.script", "ready", "DXL_STUB_ARGS=1"), 0);
    script_ok();
    started_with("--url=127.0.0.1:7790?password=******");
    /* The script's own line has it; the launcher's none. */
    log = read_home("state/dxlauncher/launcher.log");
    CHECK_INT(count(log, "sesame"), count(log, "ui script: type sesame"));
    free(log);
    char *run = read_home("state/dxlauncher/profiles/default/logs/last-run.log");
    CHECK(strstr(run, "[--url=127.0.0.1:7790?password=sesame]") != NULL);
    free(run);
    fakes_stop(&f);
}

/* Continue from Home: the latest save, by when it was made, not by its
 * slot, in the engine's --url. */
static void test_continue(void) {
    CHECK_INT(fresh_home(), 0);
    write_saves(1);
    CHECK_INT(launch_with("continue.script", "ready", STARTS_ON_SAVES), 0);
    script_ok();
    started_with("--url=?loadgame=3");
}

/* A game's start says in launcher.log how the system holds its clocks
 * (platform/governors.h), from the sysfs DXL_SYSFS names, a stand-in's
 * here: a player's log then names the firmware's power mode for the port,
 * which a report of a slow game cannot (bugs.md LPORT.41). */
static void test_governors_logged(void) {
    CHECK_INT(fresh_home(), 0);
    write_saves(1);
    CHECK_INT(sh("s='%s/sys'; c=$s/devices/system/cpu; p=$c/cpufreq/policy0; g=$s/class/devfreq/ff400000.gpu; "
                 "mkdir -p $p $g && echo 0-3 > $c/online && echo 0-3 > $c/present && "
                 "echo ondemand > $p/scaling_governor && echo 1008000 > $p/scaling_cur_freq && "
                 "echo 408000 > $p/scaling_min_freq && echo 1248000 > $p/scaling_max_freq && "
                 "echo 1296000 > $p/cpuinfo_max_freq && echo simple_ondemand > $g/governor && "
                 "echo 200000000 > $g/cur_freq && echo 200000000 > $g/min_freq && echo 520000000 > $g/max_freq",
                 home), 0);
    char env[900];
    snprintf(env, sizeof env, "%s DXL_SYSFS='%s/sys'", STARTS_ON_SAVES, home);
    CHECK_INT(launch_with("continue.script", "ready", env), 0);
    script_ok();
    char *log = read_home("state/dxlauncher/launcher.log");
    char line[2048];
    line_with(log, "] governors: ", 0, line, sizeof line);
    CHECK(strstr(line, "] governors: cores 0-3; cpu0 ondemand 1008 MHz, 408-1248 of 1296; "
                       "ff400000.gpu simple_ondemand 200 MHz, 200-520") != NULL);
    /* Once, between the start's own line and the game's end. */
    CHECK_INT(count(log, "] governors: "), 1);
    const char *started = strstr(log, "starting the game:"), *said = strstr(log, "] governors: ");
    const char *ended = strstr(log, "the game ended");
    CHECK(started && said && ended && started < said && said < ended);
    free(log);
}

/* The Saves page: a save loaded by its row; then deleted, for good. */
static void test_saves_page(void) {
    CHECK_INT(fresh_home(), 0);
    write_saves(0);
    CHECK_INT(launch_with("saves_load.script", "ready", STARTS_ON_SAVES), 0);
    script_ok();
    started_with("--url=?loadgame=10");
    CHECK_INT(launch_with("saves_delete.script", "ready", STARTS_ON_SAVES), 0);
    script_ok();
    char *gone = home_file("data/dxlauncher/profiles/default/Save/Save0010");
    CHECK(access(gone, F_OK) != 0);
    free(gone);
    char *trash = home_file("data/Trash");
    CHECK(access(trash, F_OK) != 0);
    free(trash);
}

/* A picture of 2 x 2 pixels, a 24-bit BMP as the engine writes its shots. */
static void write_bmp(const char *path) {
    unsigned char b[70];
    memset(b, 0, sizeof b);
    const unsigned head[][2] = { { 2, 70 }, { 10, 54 }, { 14, 40 }, { 18, 2 }, { 22, 2 }, { 34, 16 } };
    b[0] = 'B';
    b[1] = 'M';
    for (size_t i = 0; i < sizeof head / sizeof *head; i++)
        for (int k = 0; k < 4; k++) b[head[i][0] + k] = (unsigned char)(head[i][1] >> (8 * k));
    b[26] = 1;
    b[28] = 24;
    for (int i = 54; i < 70; i++) b[i] = (unsigned char)(i * 13);
    FILE *f = fopen(path, "wb");
    if (f) {
        fwrite(b, 1, sizeof b, f);
        fclose(f);
    }
}

/* The gallery: the profile's shot shown whole, deleted from there for
 * good. */
static void test_shots_page(void) {
    CHECK_INT(fresh_home(), 0);
    char *shot = home_file("data/dxlauncher/profiles/default/Screenshots/Shot0001.bmp");
    write_bmp(shot);
    CHECK_INT(launch("shots.script", "ready"), 0);
    script_ok();
    CHECK(access(shot, F_OK) != 0);
    free(shot);
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "Shot0001.bmp deleted") != NULL);
    free(log);
}

/* A first run from nothing on the script, a controller connected: the
 * graphics preset and the pad layout the profile was made with, by their
 * ids ("" for none of them). */
static void first_run(const char *script, char *looks, char *layout) {
    looks[0] = layout[0] = '\0';
    sh("rm -rf '%s' && mkdir -p '%s'", home, home);
    CHECK_INT(sh("DXL_HOME='%s' DXL_ENGINE='%s' DXL_STUB=ready %s DXL_UI_SCRIPT='%s/%s' "
                 "'%s/deusex-launcher' --game='%s' >>'%s/out.txt' 2>&1",
                 home, DXL_STUB_ENGINE, OUR_PADS, DXL_UI_SCRIPTS, script, app, game, home),
              0);
    script_ok();
    profile_files b;
    open_files(&b);
    CHECK(b.sys && b.usr && b.es);
    if (b.sys && b.usr && b.es) {
        dxl_stores st;
        memset(&st, 0, sizeof st);
        st.system = b.sys;
        st.user = b.usr;
        st.engine = b.es;
        const dxl_preset *p = dxl_preset_matching(&st);
        const dxl_pad_preset *l = dxl_bindings_detect(b.usr);
        snprintf(looks, 32, "%s", p ? p->id : "");
        snprintf(layout, 32, "%s", l ? l->id : "");
    }
    close_files(&b);
}

/* Back to the defaults on Graphics before the GPU probe has answered, the
 * probe's dxl-cli one that finds no GPU driver, 3 s slow: once it has, the
 * page on the software renderer, as a new profile there begins (bugs.md
 * LUI.8), not the defaults file's Vulkan. */
static void test_defaults_wait(void) {
    CHECK_INT(fresh_home(), 0);
    char cli[300], real[310];
    snprintf(cli, sizeof cli, "%s/dxl-cli", app);
    snprintf(real, sizeof real, "%s/dxl-cli.real", app);
    CHECK_INT(rename(cli, real), 0);
    FILE *f = fopen(cli, "w");
    CHECK(f != NULL);
    if (f) {
        fprintf(f, "#!/bin/sh\n"
                   "case \" $* \" in *\" --probe \"*)\n"
                   "    sleep 3\n"
                   "    printf '[Probe]\\nProbed=True\\nVulkan=False\\nGLES=False\\nGL=False\\n'\n"
                   "    exit 0 ;;\n"
                   "esac\n"
                   "exec '%s' \"$@\"\n",
                real);
        fclose(f);
        chmod(cli, 0755);
    }
    CHECK_INT(launch("defaults_wait.script", "ready"), 0);
    script_ok();
    rename(real, cli);
    profile_files b;
    open_files(&b);
    CHECK(b.es != NULL);
    if (b.es) CHECK_STR(dxl_es_choice(b.es, DXL_ES_RENDER_TYPE), "Software");
    close_files(&b);
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "probe: Vulkan 0") != NULL);
    free(log);
}

/* The preset a profile made with the engine's own graphics is: none of ours,
 * its render scale 480 lines of the display's; but As in 2000 on a display of
 * 480 lines or fewer, which it fills, its scale 1 as that preset's. The
 * display's lines are the last first run's, by its log. */
static const char *own_graphics(void) {
    static const char said[] = "lines of the panel's ";
    char *log = read_home("state/dxlauncher/launcher.log");
    const char *at = strstr(log, said);
    int lines = at ? atoi(at + strlen(said)) : 0;
    free(log);
    CHECK(lines > 0);
    return lines > DXL_ES_MIN_RENDER_LINES ? "" : "as-in-2000";
}

/* Make the profile pressed before the GPU probe has answered, then Back:
 * the press goes with the page, so Your profile, shown again once the
 * probe has answered, makes nothing until Make is pressed again. The
 * probe's dxl-cli made 3 s slow for it. */
static void test_make_waits(void) {
    CHECK_INT(sh("mv '%s/dxl-cli' '%s/dxl-cli.real' && printf '#!/bin/sh\\nsleep 3\\nexec \"%s/dxl-cli.real\" \"$@\"\\n' "
                 ">'%s/dxl-cli' && chmod +x '%s/dxl-cli'", app, app, app, app, app), 0);
    char looks[32], layout[32];
    first_run("make_waits.script", looks, layout);
    sh("mv '%s/dxl-cli.real' '%s/dxl-cli'", app, app);
    /* One profile made, by the second Make; the first press went with its
     * page. Made with Your profile's defaults: the engine's own graphics,
     * and, no pad attached, the game's own buttons, Classic (a layout is
     * applied with a pad alone: first_run_defaults' Modern). */
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK_INT(count(log, "] profile default made from "), 1);
    free(log);
    CHECK_INT(sh("test \"$(ls '%s/config/dxlauncher/profiles' | wc -l)\" = 1", home), 0);
    CHECK_STR(looks, own_graphics());
    CHECK_STR(layout, "classic");
}

/* Your profile's quick setup: as chosen; and as it comes, the engine's own
 * graphics (own_graphics) and Modern over the game's three buttons. */
static void test_first_run(void) {
    char looks[32], layout[32];
    first_run("first_run.script", looks, layout);
    CHECK_STR(looks, "enhanced");
    CHECK_STR(layout, "southpaw");
    first_run("first_run_defaults.script", looks, layout);
    CHECK_STR(looks, own_graphics());
    CHECK_STR(layout, "modern");
    /* And DXController's right stick at the port's own speed, half the
     * mod's (dxl_dxc_begin_stick; bugs.md LPORT.42). */
    profile_files b;
    open_files(&b);
    CHECK(b.sys != NULL);
    if (b.sys) CHECK_STR(value(b.sys, "DXController.ControllerSettings", "StickScaleRight"), "0.200000");
    close_files(&b);
    char *log = read_home("state/dxlauncher/launcher.log");
    CHECK(strstr(log, "] profile default begun with DXController's right stick at 0.200000, half the mod's own") != NULL);
    free(log);
}

/* GOG's installer of a stand-in game (tests/inno_writer.h, the stand-in
 * install's inis) in the home's Downloads, no game given
 * (tests/ui/unpack.script): the first run lists it, unpacks the game from
 * it into Downloads/Deus Ex beside it, and makes the profile from that. */
static void test_unpack(void) {
    char exe[700], inis[700];
    sh("rm -rf '%s' && mkdir -p '%s/Downloads'", home, home);
    snprintf(exe, sizeof exe, "%s/Downloads/setup_deus_ex_goty_stand_in.exe", home);
    snprintf(inis, sizeof inis, "%s/install/System", DXL_FIXTURES);
    CHECK_INT(iw_deus_ex(exe, 1, inis), 0);
    CHECK_INT(sh("HOME='%s' DXL_HOME='%s' DXL_ENGINE='%s' DXL_STUB=ready %s DXL_UI_SCRIPT='%s/unpack.script' "
                 "'%s/deusex-launcher' >>'%s/out.txt' 2>&1",
                 home, home, DXL_STUB_ENGINE, OUR_PADS, DXL_UI_SCRIPTS, app, home),
              0);
    script_ok();
    char *got = home_file("Downloads/Deus Ex/System/DeusEx.exe");
    CHECK(dxl_path_exists(got));
    free(got);
    char *ini = read_home("config/dxlauncher/launcher.ini");
    CHECK(strstr(ini, "Downloads/Deus Ex") != NULL);
    free(ini);
}

/* The installer in --game's folder, a PortMaster port's gamedata, beside the
 * note the package ships there (ports/portmaster/port.sh, pm_tree): the
 * finder lists the folder first, after the page has drawn the installer, and
 * the focus stays on the installer; the game unpacked into that folder, the
 * note no reason to unpack it elsewhere. */
static void test_unpack_given(void) {
    char data[600], exe[700], inis[700];
    sh("rm -rf '%s' && mkdir -p '%s/gamedata'", home, home);
    snprintf(data, sizeof data, "%s/gamedata", home);
    CHECK_INT(sh("echo 'Copy the game here.' > '%s/PUT_GAME_FILES_HERE.txt'", data), 0);
    snprintf(exe, sizeof exe, "%s/setup_deus_ex_goty_stand_in.exe", data);
    snprintf(inis, sizeof inis, "%s/install/System", DXL_FIXTURES);
    CHECK_INT(iw_deus_ex(exe, 1, inis), 0);
    CHECK_INT(sh("HOME='%s' DXL_HOME='%s' DXL_ENGINE='%s' DXL_STUB=ready %s DXL_UI_SCRIPT='%s/unpack_given.script' "
                 "'%s/deusex-launcher' --game='%s' >>'%s/out.txt' 2>&1",
                 home, home, DXL_STUB_ENGINE, OUR_PADS, DXL_UI_SCRIPTS, app, data, home),
              0);
    script_ok();
    char *got = home_file("gamedata/System/DeusEx.exe");
    CHECK(dxl_path_exists(got));
    free(got);
}

int dxl_test_failures = 0;
const char *dxl_test_current = "(none)";

/* A package's header alone, of version 68, by its GUID's four words. */
static int write_package(const char *path, const uint32_t guid[4]) {
    uint32_t words[15] = { 0x9E2A83C1u, 68, 1, 0, 0, 0, 0, 0, 0, guid[0], guid[1], guid[2], guid[3], 0, 0 };
    unsigned char b[sizeof words];
    for (size_t i = 0; i < sizeof words / sizeof *words; i++)
        for (int k = 0; k < 4; k++) b[i * 4 + k] = (unsigned char)(words[i] >> (8 * k));
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    size_t n = fwrite(b, 1, sizeof b, f);
    return fclose(f) == 0 && n == sizeof b ? 0 : -1;
}

/* The stand-in install: tests/fixtures/install/'s inis, 1112fm's packages
 * by their GUIDs (core/gamedb.c), the rest the launcher asks for there as
 * files of a byte, a DeusEx.exe no stock one -- played by packages, as the
 * stub engine's game-by-packages lets it (bugs.md D.89). */
static int stand_in(const char *g) {
    static const uint32_t core[4] = { 0xBFC9A4E4u, 0x44E3B749u, 0xB688A995u, 0x29BD75C1u };
    static const uint32_t engine[4] = { 0x51EA2E91u, 0x4B953003u, 0x5CB94784u, 0xFF411102u };
    static const uint32_t deusex[4] = { 0xCADECA6Bu, 0x4EB3B7FFu, 0x1F0CB592u, 0x21ECCC8Eu };
    if (sh("rm -rf '%s' && mkdir -p '%s/System' '%s/Maps' '%s/Save' && cp '%s/install/System/'*.ini '%s/System/' && "
           "printf x > '%s/System/DeusEx.exe' && printf x > '%s/System/Extension.u' && "
           "printf x > '%s/System/DeusExUI.u' && printf x > '%s/Maps/DX.dx'",
           g, g, g, g, DXL_FIXTURES, g, g, g, g, g) != 0)
        return -1;
    char p[700];
    snprintf(p, sizeof p, "%s/System/Core.u", g);
    if (write_package(p, core) != 0) return -1;
    snprintf(p, sizeof p, "%s/System/Engine.u", g);
    if (write_package(p, engine) != 0) return -1;
    snprintf(p, sizeof p, "%s/System/DeusEx.u", g);
    return write_package(p, deusex);
}

/* The groups' tests, by name: ctest runs each group as a test of its own,
 * so the groups run side by side (tests/CMakeLists.txt). */
static const struct { const char *name; void (*fn)(void); } tests[] = {
#define T(fn) { #fn, fn }
    T(test_settings_roundtrip), T(test_settings_kept), T(test_recovery), T(test_remap_pad),
    T(test_padwizard_pad_only), T(test_pad_test), T(test_engine_and_game), T(test_play_refused),
    T(test_graphics_then_home), T(test_profiles), T(test_mods),
    T(test_multiplayer), T(test_continue), T(test_governors_logged), T(test_saves_page), T(test_shots_page),
    T(test_first_run), T(test_make_waits), T(test_defaults_wait), T(test_unpack), T(test_unpack_given),
#undef T
};

int main(int argc, char **argv) {
    /* --count n: tests/CMakeLists.txt's groups name n tests, every one of
     * these: a test no group names would never run. */
    if (argc == 3 && !strcmp(argv[1], "--count")) {
        size_t want = sizeof tests / sizeof *tests;
        if ((size_t)atoi(argv[2]) != want) {
            fprintf(stderr, "the groups name %s tests of %zu\n", argv[2], want);
            return 1;
        }
        printf("ok\n");
        return 0;
    }
    /* Headless: SDL's offscreen window, its OpenGL by EGL's surfaceless
     * Mesa where there is one (llvmpipe on a runner), its software renderer
     * where not -- no desktop's display, no window on the desk, the same
     * pages drawn the same way; a script's shot as a desktop's. The desk's
     * display only where DXL_UI_ON_DESK=1 asks for it, to watch a run. */
    const char *desk = getenv("DXL_UI_ON_DESK");
    if (!(desk && !strcmp(desk, "1"))) {
        setenv("SDL_VIDEO_DRIVER", "offscreen", 1);
        unsetenv("WAYLAND_DISPLAY");
        unsetenv("DISPLAY");
    }
    dxl_test_runtime();   /* its launchers' locks and channels in a folder of the test's */
    /* DXL_UI_STAND_IN=1: the stand-in even where gamefiles/ has the game,
     * as CI runs it. */
    const char *force = getenv("DXL_UI_STAND_IN");
    char exe[700];
    snprintf(exe, sizeof exe, "%s/System/DeusEx.exe", force && !strcmp(force, "1") ? "/nonexistent" : DXL_GAME);
    if (access(exe, F_OK) == 0) {
        snprintf(game, sizeof game, "%s", DXL_GAME);
    } else {
        snprintf(game, sizeof game, "/tmp/dxl-uigame-%d", (int)getpid());
        if (stand_in(game) != 0) {
            fprintf(stderr, "cannot make the stand-in install %s\n", game);
            return 1;
        }
        standing_in = 1;
        /* The stub engine as DXEngine is: an install of no stock exe
         * played by its packages (the cases naming their own features add
         * it themselves). */
        setenv("DXL_STUB_FEATURES", "userdir game-by-packages", 1);
        printf("no install in %s: the stand-in, %s\n", DXL_GAME, game);
    }
    /* No beacon of the local network's in the scripts' server lists: what
     * a server on this network says changes no script. */
    setenv("DXL_LAN", "none", 1);
    snprintf(app, sizeof app, "/tmp/dxl-uiapp-%d", (int)getpid());
    snprintf(home, sizeof home, "/tmp/dxl-uihome-%d", (int)getpid());
    /* The machine's home out of reach: the finder walks HOME's Steam and
     * Wine folders and the engine's files are looked for in XDG_DATA_HOME,
     * so a run on another machine, or this one's next install, would find
     * other things. HOME is a folder of the run's own, kept empty, the
     * launcher's own files DXL_HOME's. */
    char machine_home[600];
    snprintf(machine_home, sizeof machine_home, "/tmp/dxl-uimachine-%d", (int)getpid());
    if (sh("rm -rf '%s' && mkdir -p '%s'", machine_home, machine_home) != 0) return 1;
    /* X11's cookie stays found where it was found by HOME's */
    const char *real_home = getenv("HOME");
    if (!getenv("XAUTHORITY") && real_home) {
        char xauth[700];
        snprintf(xauth, sizeof xauth, "%s/.Xauthority", real_home);
        if (access(xauth, R_OK) == 0) setenv("XAUTHORITY", xauth, 1);
    }
    setenv("HOME", machine_home, 1);
    static const char *xdg[] = { "XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME" };
    for (size_t i = 0; i < sizeof xdg / sizeof *xdg; i++) unsetenv(xdg[i]);
    /* The programs copied, so each finds data/ beside itself. */
    if (sh("rm -rf '%s' && mkdir -p '%s' && cp '%s' '%s' '%s/' && ln -s '%s' '%s/data'", app, app, DXL_LAUNCHER,
           DXL_CLI, app, DXL_DATA, app) != 0) {
        fprintf(stderr, "cannot make %s\n", app);
        return 1;
    }
    /* The tests named, or every one: each named must be one of them. */
    size_t n = sizeof tests / sizeof *tests;
    for (int a = 1; a < argc; a++) {
        size_t i = 0;
        while (i < n && strcmp(argv[a], tests[i].name) != 0) i++;
        if (i == n) {
            fprintf(stderr, "no test %s\n", argv[a]);
            return 1;
        }
    }
    for (size_t i = 0; i < n; i++) {
        int named = argc == 1;
        for (int a = 1; a < argc && !named; a++) named = !strcmp(argv[a], tests[i].name);
        if (!named) continue;
        dxl_test_current = tests[i].name;
        tests[i].fn();
    }
    if (!dxl_test_failures) sh("rm -rf '%s' '%s' '%s'", app, home, machine_home);
    if (!dxl_test_failures && standing_in) sh("rm -rf '%s'", game);
    else fprintf(stderr, "kept for a look: %s, %s\n", app, home);
    if (dxl_test_failures) {
        fprintf(stderr, "%d check(s) failed\n", dxl_test_failures);
        return 1;
    }
    printf("ok\n");
    return 0;
}
