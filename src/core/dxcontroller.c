/* core/dxcontroller.h: the option's rules, the patched DeusEx.u, and what a
 * start writes for the mod and takes back. */
#include "core/dxcontroller.h"
#include "core/bindings.h"
#include "core/cmdline.h"
#include "core/engine_settings.h"
#include "core/log.h"
#include "core/patch.h"
#include "core/paths.h"
#include "core/sha1.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* profile.ini: what a start changed, kept before it changes it --
 * [DXController.Undo] Made, and the player's Console and Root where the ini
 * had them; [DXController.Input] the player's own bindings of the keys the
 * mod binds, where User.ini had them. */
#define UNDO  "DXController.Undo"
#define INPUT "DXController.Input"
#define ENGINE_SECTION "Engine.Engine"
/* The game's own, Default.ini's: a console the stock DeusEx.u has. */
#define STOCK_CONSOLE "Engine.Console"
#define STOCK_ROOT    "DeusEx.DeusExRootWindow"

/* The mod's launcher's bindings (its README's Controls): the triggers, the
 * shoulders and the stick clicks are its console's own, bound to nothing.
 * The keys past JoyR are the stickless layouts' alone (NULL here: the mod's
 * layout leaves the player's). */
static const dxl_dxc_binding bindings[] = {
    { "Joy1", "Jump" }, { "Joy2", "ReloadWeapon" }, { "Joy3", "ParseRightClick" }, { "Joy4", "SwitchAmmo" },
    { "Joy5", "" }, { "Joy6", "" }, { "Joy7", "TogglePlayerMenuWindow" }, { "Joy8", "ShowMainMenu" },
    { "Joy9", "" }, { "Joy10", "" }, { "Joy11", "" }, { "Joy12", "" }, { "Joy13", "" }, { "Joy14", "" },
    { "Joy15", "" }, { "Joy16", "" },
    { "JoyPovUp", "ActivateBelt 1" }, { "JoyPovLeft", "ActivateBelt 2" }, { "JoyPovRight", "ActivateBelt 3" },
    { "JoyPovDown", "ActivateBelt 4" },
    { "JoyX", "Axis aStrafe" }, { "JoyY", "Axis aBaseY" }, { "JoyU", "Axis aTurn" }, { "JoyV", "Axis aLookUp" },
    { "JoyZ", "" }, { "JoyR", "" },
    { "F13", NULL }, { "F14", NULL }, { "F15", NULL }, { "F16", NULL }, { "F17", NULL }, { "F18", NULL },
    { "F19", NULL }, { "F20", NULL }, { "F22", NULL },
};

/* A pad with fewer than two sticks (dxl_dxc_sticks): the mod's layout with
 * the d-pad moving and turning (none) or looking and turning (one), the
 * left trigger a shift the engine reads ([DXEngine.GamepadShift], below)
 * under which the buttons send keys of their own -- the d-pad F13 to F16,
 * A the left stick's click (Joy9: crouch, Toggle Crouch on; in the
 * inventory, change ammo), B the right one's (Joy10: in the inventory,
 * drop), X F17, Y F18, the shoulders F19 and F20, Start F22 -- and the
 * d-pad round the wheels while a shoulder holds one open. A tap of the
 * d-pad turns or looks a little, a hold faster (the engine's RAMP=): the
 * turn from a fifth of 180 to all of it over half a second, some 25 to 125
 * degrees a second at the game's field of view, a 0.1 s tap some 3 degrees
 * (the keyboard's TurnLeft, 150, some 104); the look from 0.3 of the
 * keyboard's 100 to all of it over 0.4 s, some 21 to 69 degrees a second
 * (DXEngine's tools/dxcap/timelines/pad-shift.txt measures them). */
#define TURN_LEFT  "Axis aBaseX Speed=-180 Ramp=0.5 RampFrom=0.2"
#define TURN_RIGHT "Axis aBaseX Speed=+180 Ramp=0.5 RampFrom=0.2"
#define LOOK_UP    "Axis aLookUp Speed=+100 Ramp=0.4 RampFrom=0.3"
#define LOOK_DOWN  "Axis aLookUp Speed=-100 Ramp=0.4 RampFrom=0.3"
static const char *const stickless_layout[2][sizeof bindings / sizeof *bindings] = {
    { /* no sticks */
      "Jump", "ReloadWeapon", "ParseRightClick", "SwitchAmmo", "", "", "TogglePlayerMenuWindow", "ShowMainMenu",
      "", "", "", "", "", "", "", "",
      "MoveForward", TURN_LEFT, TURN_RIGHT, "MoveBackward",
      "Axis aStrafe", "Axis aBaseY", "Axis aTurn", "Axis aLookUp", "", "",
      LOOK_UP, LOOK_DOWN, "StrafeLeft", "StrafeRight", "ToggleScope", "ToggleLaser",
      "LeanLeft", "LeanRight", "QuickSave" },
    { /* one stick, the left */
      "Jump", "ReloadWeapon", "ParseRightClick", "SwitchAmmo", "", "", "TogglePlayerMenuWindow", "ShowMainMenu",
      "", "", "", "", "", "", "", "",
      LOOK_UP, TURN_LEFT, TURN_RIGHT, LOOK_DOWN,
      "Axis aStrafe", "Axis aBaseY", "Axis aTurn", "Axis aLookUp", "", "",
      "ActivateBelt 1", "ActivateBelt 4", "ActivateBelt 2", "ActivateBelt 3", "ToggleScope", "ToggleLaser",
      "LeanLeft", "LeanRight", "QuickSave" },
};

/* The engine's shift for the stickless layouts, in the system ini: the
 * left trigger, each button's key under it, the d-pad round the wheels.
 * The launcher's own section: a start writes it whole or takes it away. */
#define SHIFT_SECTION "DXEngine.GamepadShift"
static const char *const shift_lines[][2] = {
    { "Shift", "lefttrigger" }, { "DpadWheel", "True" },
    { "dpup", "F13" }, { "dpdown", "F14" }, { "dpleft", "F15" }, { "dpright", "F16" },
    { "a", "Joy9" }, { "b", "Joy10" }, { "x", "F17" }, { "y", "F18" },
    { "leftshoulder", "F19" }, { "rightshoulder", "F20" }, { "start", "F22" },
};

/* The game's Toggle Crouch, on while a stickless layout plays: its crouch is
 * the shift and A together, which leave the d-pad to move only once let go */
#define PLAYER_SECTION "DeusEx.DeusExPlayer"
#define TOGGLE_CROUCH  "bToggleCrouch"

/* Where it is always on (DXL_DXC_ALWAYS), a multiplayer game, which runs
 * without it, has its layout on the engine's own pad, the player's own
 * bindings of the same keys kept and put back as for the mod: the same
 * keys, in the same order. The engine's pad reads A, B, X and Y as Joy1 to
 * Joy4, the shoulders Joy5 and Joy6, Back and Start Joy7 and Joy8, the
 * stick clicks Joy9 and Joy10, the triggers buttons Joy11 and Joy12, its
 * axes -100 to 100: the stock game's commands where the mod's wheels and
 * menu are its own (bugs.md ENG.74). */
static const char *const mp_layout[] = {
    "Jump", "ReloadWeapon", "ParseRightClick", "SwitchAmmo",
    "PrevBeltItem", "NextBeltItem", "ShowInventoryWindow", "ShowMainMenu",
    "Duck", "ToggleLaser", "ToggleScope", "ParseLeftClick|Fire", "", "",
    "", "",
    "ActivateBelt 1", "ActivateBelt 2", "ActivateBelt 3",
    "ActivateBelt 4",
    "Axis aStrafe Speed=3.75", "Axis aBaseY Speed=3.75", "Axis aBaseX Speed=3.75", "Axis aLookUp Speed=2.25",
    "", "",
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
};
_Static_assert(sizeof mp_layout / sizeof *mp_layout == sizeof bindings / sizeof *bindings,
               "the multiplayer layout binds the mod's keys");

size_t dxl_dxc_binding_count(void) { return sizeof bindings / sizeof *bindings; }
const char *dxl_dxc_multiplayer_binding(size_t i) { return i < dxl_dxc_binding_count() ? mp_layout[i] : NULL; }
const dxl_dxc_binding *dxl_dxc_binding_at(size_t i) { return i < dxl_dxc_binding_count() ? &bindings[i] : NULL; }
const char *dxl_dxc_stickless_binding(int sticks, size_t i) {
    return sticks >= 0 && sticks < 2 && i < dxl_dxc_binding_count() ? stickless_layout[sticks][i] : NULL;
}

int dxl_dxc_sticks(void) {
    const char *v = getenv(DXL_DXC_STICKS_ENV);
    if (v && (!strcmp(v, "0") || !strcmp(v, "1"))) return *v - '0';
    return 2;
}

/* The layouts a start writes, by the name profile.ini keeps of it
 * ([DXController.Undo] Layout): the mod's (none kept), a multiplayer
 * game's, and the stickless two. */
typedef enum { LAYOUT_MOD, LAYOUT_MULTIPLAYER, LAYOUT_NO_STICKS, LAYOUT_ONE_STICK } layout_id;
static const char *const layout_names[] = { NULL, "multiplayer", "sticks0", "sticks1" };

static layout_id layout_kept(const dxl_profile *p) {
    const char *v = dxl_ini_get(p->ini, "DXController.Undo", "Layout");
    for (int i = 1; v && i < 4; i++)
        if (!strcmp(v, layout_names[i])) return (layout_id)i;
    return LAYOUT_MOD;
}

/* The i-th key's binding in the layout, or NULL where it leaves the
 * player's */
static const char *layout_binding(layout_id l, size_t i) {
    switch (l) {
    case LAYOUT_MULTIPLAYER: return mp_layout[i];
    case LAYOUT_NO_STICKS: return stickless_layout[0][i];
    case LAYOUT_ONE_STICK: return stickless_layout[1][i];
    default: return bindings[i].binding;
    }
}

int dxl_dxc_option(const dxl_profile *p) { return dxl_ini_get_bool(p->ini, "Profile", DXL_DXC_OPTION, 1); }

static char *app_file(const dxl_dxc_place *w, const char *leaf) {
    char *dir = dxl_path_join(w->app_data, DXL_DXC_FOLDER);
    char *f = dxl_path_join(dir, leaf);
    free(dir);
    return f;
}

/* The player's DeusEx.u's SHA-1, read again only when its size or time
 * changed: the Controller page asks each frame. */
static int stock_sha1(const char *path, char hex[41]) {
    static char last_path[1024], last_hex[41];
    static long long last_size = -1;
    static long long last_time = -1;
    long long size = dxl_path_size(path);
    long long time = dxl_path_mtime(path);
    if (size >= 0 && size == last_size && time == last_time && !strcmp(path, last_path)) {
        memcpy(hex, last_hex, 41);
        return 0;
    }
    if (size < 0 || dxl_sha1_file(path, hex) != 0) return -1;
    snprintf(last_path, sizeof last_path, "%s", path);
    memcpy(last_hex, hex, 41);
    last_size = size;
    last_time = time;
    return 0;
}

int dxl_dxc_able(const dxl_dxc_place *w, char *why, size_t size) {
    const char *mod = dxl_profile_get(w->profile, "Mod");
    if (mod && *mod) {
        snprintf(why, size, "A mod's profile plays the mod alone: DXController is for the game itself.");
        return 0;
    }
    if (!w->engine_has) {
        snprintf(why, size, "This engine has no pad mode for it: the one that came with the launcher has, "
                            "chosen in Settings, Launcher, The engine.");
        return 0;
    }
    char *patch = app_file(w, DXL_DXC_PATCH), *package = app_file(w, DXL_DXC_PACKAGE);
    dxl_patch_info info;
    int whole = dxl_patch_info_read(patch, &info, NULL) == 0 && dxl_path_size(package) > 0;
    free(patch);
    free(package);
    if (!whole) {
        snprintf(why, size, "The launcher's data/%s is not whole, DXController.u or its patch missing: "
                            "install the launcher again.",
                 DXL_DXC_FOLDER);
        return 0;
    }
    char *stock = w->game_system ? dxl_path_resolve_ci(w->game_system, "DeusEx.u") : NULL;
    char hex[41];
    int ours = stock && stock_sha1(stock, hex) == 0 && !strcmp(hex, info.source_sha1);
    free(stock);
    if (!ours) {
        snprintf(why, size, "The game's DeusEx.u is not the one the patch is for (GOG's and Steam's): a "
                            "translation or a mod changed it.");
        return 0;
    }
    return 1;
}

char *dxl_dxc_make(const dxl_dxc_place *w, dxl_err *err) {
    char *patch = app_file(w, DXL_DXC_PATCH);
    dxl_patch_info info;
    if (dxl_patch_info_read(patch, &info, err) != 0) {
        free(patch);
        return NULL;
    }
    char leaf[32];
    snprintf(leaf, sizeof leaf, "%.12s-%.12s", info.source_sha1, info.result_sha1);
    char *base = dxl_path_join(w->data_home, DXL_DXC_FOLDER), *dir = dxl_path_join(base, leaf);
    char *made = dxl_path_join(dir, "DeusEx.u"), *stock = dxl_path_resolve_ci(w->game_system, "DeusEx.u");
    char hex[41];
    int rc = 0;
    if (dxl_path_size(made) != (long long)info.result_size || dxl_sha1_file(made, hex) != 0 ||
        strcmp(hex, info.result_sha1) != 0) {
        if (!stock) {
            dxl_err_set(err, "the game's System has no DeusEx.u");
            rc = -1;
        } else if (dxl_path_mkdirs(dir) != 0) {
            dxl_err_set(err, "cannot make %s", dir);
            rc = -1;
        } else {
            rc = dxl_patch_apply(stock, patch, made, err);
        }
    }
    free(patch);
    free(base);
    free(made);
    free(stock);
    if (rc != 0) {
        free(dir);
        return NULL;
    }
    return dir;
}

/* A made folder's name: <12 hex digits>-<12 hex digits> (dxl_dxc_make). */
static int made_leaf(const char *s) {
    if (strlen(s) != 25 || s[12] != '-') return 0;
    for (int i = 0; i < 25; i++)
        if (i != 12 && !strchr("0123456789abcdef", s[i])) return 0;
    return 1;
}

/* A path of the profile's that is one of ours: the packages ("*.u") of a
 * folder named dxcontroller (the app's), or of a made folder in one (the
 * data home's), by either slash; not a mod's own System beneath a folder
 * of that name. */
static int ours(const char *value) {
    size_t n = strlen(value);
    if (n < 5 || dxl_stricmp(value + n - 3, "*.u") != 0 || (value[n - 4] != '/' && value[n - 4] != '\\'))
        return 0;
    char *v = dxl_xstrndup(value, n - 4);
    for (char *c = v; *c; c++)
        if (*c == '\\') *c = '/';
    const char *last = strrchr(v, '/');
    int hit = !dxl_stricmp(last ? last + 1 : v, DXL_DXC_FOLDER);
    if (!hit && last && made_leaf(last + 1)) {
        *(char *)last = '\0';
        const char *up = strrchr(v, '/');
        hit = !dxl_stricmp(up ? up + 1 : v, DXL_DXC_FOLDER);
    }
    free(v);
    return hit;
}

/* The profile's paths without ours; with first's before them, when given.
 * Left as they are where they are so already. */
static void set_paths(dxl_ini *sys, const char *const *first, size_t nfirst) {
    size_t n = dxl_ini_get_all(sys, "Core.System", "Paths", NULL, 0), kept = 0;
    const char **values = dxl_xmalloc((n + 1) * sizeof *values);
    dxl_ini_get_all(sys, "Core.System", "Paths", values, n);
    char **copies = dxl_xmalloc((n + 1) * sizeof *copies);
    int changed = 0;
    for (size_t i = 0; i < n; i++) {
        if (i < nfirst ? strcmp(values[i], first[i]) != 0 : ours(values[i])) changed = 1;
        if (!ours(values[i])) copies[kept++] = dxl_xstrdup(values[i]);
    }
    if (n < nfirst) changed = 1;
    free(values);
    if (changed) {
        dxl_ini_remove(sys, "Core.System", "Paths");
        for (size_t i = 0; i < nfirst; i++) dxl_ini_append(sys, "Core.System", "Paths", first[i]);
        for (size_t i = 0; i < kept; i++) dxl_ini_append(sys, "Core.System", "Paths", copies[i]);
    }
    for (size_t i = 0; i < kept; i++) free(copies[i]);
    free(copies);
}

static void set_or_remove(dxl_ini *ini, const char *section, const char *key, const char *value) {
    if (value) {
        const char *now = dxl_ini_get(ini, section, key);
        if (!now || strcmp(now, value) != 0) dxl_ini_set(ini, section, key, value);
    } else if (dxl_ini_get(ini, section, key)) {
        dxl_ini_remove(ini, section, key);
    }
}

static char *settings_json(const dxl_dxc_place *w, char **def) {
    *def = dxl_path_join(w->app_data, "engine-settings.json.default");
    return dxl_path_join(w->profile->engine_dir, "Settings.json");
}

/* The engine's pad in the mod's mode, or not: Settings.json written where
 * it changes. */
static int pad_mode(const dxl_dxc_place *w, int on, dxl_err *err) {
    char *def, *json = settings_json(w, &def);
    dxl_engine_settings *es = dxl_es_open(json, def);
    int rc = 0;
    if (dxl_es_bool(es, DXL_ES_PAD_DXCONTROLLER) != on || (on && !dxl_es_existed(es))) {
        dxl_es_set_bool(es, DXL_ES_PAD_DXCONTROLLER, on);
        rc = dxl_es_save(es, err);
    }
    dxl_es_free(es);
    free(json);
    free(def);
    return rc;
}

static int recorded(const dxl_profile *p) { return dxl_ini_get(p->ini, UNDO, "Made") != NULL; }

/* The player's Toggle Crouch put back as kept: removed where the ini had
 * none, with the section where that leaves it empty (the start made it). */
static void crouch_back(const dxl_dxc_place *w) {
    dxl_ini *usr = dxl_config_user_ini(w->config);
    set_or_remove(usr, PLAYER_SECTION, TOGGLE_CROUCH, dxl_ini_get(w->profile->ini, UNDO, TOGGLE_CROUCH));
    if (dxl_ini_has_section(usr, PLAYER_SECTION) && dxl_ini_pairs(usr, PLAYER_SECTION, NULL, NULL, 0) == 0)
        dxl_ini_remove_section(usr, PLAYER_SECTION);
}

int dxl_dxc_rest(const dxl_dxc_place *w, dxl_err *err) {
    dxl_ini *sys = dxl_config_ini(w->config), *usr = dxl_config_user_ini(w->config);
    dxl_ini *pini = w->profile->ini;
    int had = recorded(w->profile);
    /* Not the stock DeusEx.u's console and root with our packages gone: the
     * player's where kept, else the game's own. */
    const char *names[2] = { "Console", "Root" }, *ours_now[2] = { DXL_DXC_CONSOLE, DXL_DXC_ROOT };
    const char *stock[2] = { STOCK_CONSOLE, STOCK_ROOT };
    int changed = 0;
    for (int i = 0; i < 2; i++) {
        const char *now = dxl_ini_get(sys, ENGINE_SECTION, names[i]);
        if (had) {
            const char *was = dxl_ini_get(pini, UNDO, names[i]);
            if (!now || !was || strcmp(now, was) != 0) changed = 1;
            set_or_remove(sys, ENGINE_SECTION, names[i], was);
        } else if (now && !dxl_stricmp(now, ours_now[i])) {
            dxl_ini_set(sys, ENGINE_SECTION, names[i], stock[i]);
            changed = 1;
        }
    }
    size_t before = dxl_ini_get_all(sys, "Core.System", "Paths", NULL, 0);
    set_paths(sys, NULL, 0);
    if (dxl_ini_get_all(sys, "Core.System", "Paths", NULL, 0) != before) changed = 1;
    /* The layout the start wrote: the mod's, a multiplayer game's or a
     * stickless one; the keys it left the player's are the player's */
    layout_id layout = layout_kept(w->profile);
    for (size_t i = 0; had && i < dxl_dxc_binding_count(); i++) {
        const char *was = dxl_ini_get(pini, INPUT, bindings[i].key);
        const char *now = dxl_ini_get(usr, DXL_INPUT_SECTION, bindings[i].key);
        const char *ours = layout_binding(layout, i);
        if (!ours) continue;
        /* A binding the game wrote while the mod was on, neither the mod's
         * nor the player's kept one: dropped for the player's, and said. */
        int kept = now && was ? !strcmp(now, was) : now == was;
        if (now && dxl_stricmp(now, ours) != 0 && !kept) {
            if (was)
                dxl_log("DXController: %s set back to the player's \"%s\", the \"%s\" a game with it on wrote dropped",
                        bindings[i].key, was, now);
            else
                dxl_log("DXController: %s taken away, the player's none, the \"%s\" a game with it on wrote dropped",
                        bindings[i].key, now);
        }
        set_or_remove(usr, DXL_INPUT_SECTION, bindings[i].key, was);
    }
    /* A stickless layout's: the engine's shift gone, the player's Toggle
     * Crouch back */
    if (dxl_ini_has_section(sys, SHIFT_SECTION)) {
        dxl_ini_remove_section(sys, SHIFT_SECTION);
        changed = 1;
    }
    if (had && (layout == LAYOUT_NO_STICKS || layout == LAYOUT_ONE_STICK)) crouch_back(w);
    if (!had && !changed) {
        /* Nothing of ours in the inis: the pad's mode alone, where a start
         * was cut short before it put it back. */
        return pad_mode(w, 0, err) == 0 ? 0 : -1;
    }
    /* The inis first: the console and the paths in one file, together. */
    if (dxl_config_save(w->config, err) != 0) return -1;
    if (pad_mode(w, 0, err) != 0) return -1;
    if (had) {
        dxl_ini_empty_section(pini, UNDO);
        dxl_ini_empty_section(pini, INPUT);
        if (dxl_profile_save(w->profile, err) != 0) return -1;
    }
    return 1;
}

/* What the start is about to change, kept in profile.ini and written before
 * anything is: once, so a start after one cut short keeps the player's. */
static int record(const dxl_dxc_place *w, dxl_err *err) {
    if (recorded(w->profile)) return 0;
    dxl_ini *sys = dxl_config_ini(w->config), *usr = dxl_config_user_ini(w->config);
    dxl_ini *pini = w->profile->ini;
    dxl_ini_empty_section(pini, UNDO);
    dxl_ini_empty_section(pini, INPUT);
    const char *names[2] = { "Console", "Root" };
    for (int i = 0; i < 2; i++) {
        const char *v = dxl_ini_get(sys, ENGINE_SECTION, names[i]);
        if (v) dxl_ini_set(pini, UNDO, names[i], v);
    }
    for (size_t i = 0; i < dxl_dxc_binding_count(); i++) {
        const char *v = dxl_ini_get(usr, DXL_INPUT_SECTION, bindings[i].key);
        if (v) dxl_ini_set(pini, INPUT, bindings[i].key, v);
    }
    const char *crouch = dxl_ini_get(usr, PLAYER_SECTION, TOGGLE_CROUCH);
    if (crouch) dxl_ini_set(pini, UNDO, TOGGLE_CROUCH, crouch);
    dxl_ini_set(pini, UNDO, "Made", "1");
    return dxl_profile_save(w->profile, err);
}

/* A layout written over whatever a start cut short left: each key it binds
 * set, each it leaves the player's put back as kept; the engine's shift and
 * Toggle Crouch for a stickless one, else the player's. */
static void write_layout(const dxl_dxc_place *w, layout_id l) {
    dxl_ini *sys = dxl_config_ini(w->config), *usr = dxl_config_user_ini(w->config);
    dxl_ini *pini = w->profile->ini;
    layout_id before = layout_kept(w->profile);
    for (size_t i = 0; i < dxl_dxc_binding_count(); i++) {
        const char *b = layout_binding(l, i);
        if (b) set_or_remove(usr, DXL_INPUT_SECTION, bindings[i].key, b);
        else if (layout_binding(before, i)) set_or_remove(usr, DXL_INPUT_SECTION, bindings[i].key,
                                                          dxl_ini_get(pini, INPUT, bindings[i].key));
    }
    int stickless = l == LAYOUT_NO_STICKS || l == LAYOUT_ONE_STICK;
    if (stickless) {
        int whole = dxl_ini_has_section(sys, SHIFT_SECTION);
        for (size_t i = 0; whole && i < sizeof shift_lines / sizeof *shift_lines; i++) {
            const char *v = dxl_ini_get(sys, SHIFT_SECTION, shift_lines[i][0]);
            whole = v && !strcmp(v, shift_lines[i][1]) &&
                    dxl_ini_get_all(sys, SHIFT_SECTION, shift_lines[i][0], NULL, 0) == 1;
        }
        whole = whole && dxl_ini_pairs(sys, SHIFT_SECTION, NULL, NULL, 0) ==
                         sizeof shift_lines / sizeof *shift_lines;
        if (!whole) {
            dxl_ini_remove_section(sys, SHIFT_SECTION);
            for (size_t i = 0; i < sizeof shift_lines / sizeof *shift_lines; i++)
                dxl_ini_append(sys, SHIFT_SECTION, shift_lines[i][0], shift_lines[i][1]);
        }
        set_or_remove(usr, PLAYER_SECTION, TOGGLE_CROUCH, "True");
    } else {
        if (dxl_ini_has_section(sys, SHIFT_SECTION)) dxl_ini_remove_section(sys, SHIFT_SECTION);
        if (before == LAYOUT_NO_STICKS || before == LAYOUT_ONE_STICK) crouch_back(w);
    }
    if (layout_names[l]) dxl_ini_set(pini, UNDO, "Layout", layout_names[l]);
    else dxl_ini_remove(pini, UNDO, "Layout");
}

int dxl_dxc_start(const dxl_dxc_place *w, int multiplayer, char *why, size_t size) {
    dxl_err e;
    why[0] = '\0';
    int wanted = dxl_dxc_option(w->profile);
    char able_why[300];
    int able = wanted && dxl_dxc_able(w, able_why, sizeof able_why);
    char *dir = NULL;
    if (able && !multiplayer) {
        dir = dxl_dxc_make(w, &e);
        if (!dir) snprintf(why, size, "DXController is off for this game: its DeusEx.u could not be made: %s",
                           dxl_err_msg(&e));
    }
    /* A failure is kept for the Controller page until a start that is not
     * one. */
    const char *problem = dxl_profile_get(w->profile, DXL_DXC_PROBLEM);
    if (why[0] || (problem && *problem)) {
        if (why[0]) dxl_profile_set(w->profile, DXL_DXC_PROBLEM, why);
        else dxl_ini_remove(w->profile->ini, "Profile", DXL_DXC_PROBLEM);
    }
    if (!dir) {
        if (dxl_dxc_rest(w, &e) < 0 && !why[0])
            snprintf(why, size, "DXController's changes could not be taken back: %s", dxl_err_msg(&e));
        if (why[0]) return -1;
#ifdef DXL_DXC_ALWAYS
        /* Its layout on the engine's own pad for the multiplayer game, the
         * player's bindings kept as for the mod */
        if (able && multiplayer) {
            if (record(w, &e) != 0) {
                snprintf(why, size, "DXController's layout not set for this game: profile.ini could not keep the "
                                    "player's own: %s", dxl_err_msg(&e));
                return -1;
            }
            write_layout(w, LAYOUT_MULTIPLAYER);
            if (dxl_profile_save(w->profile, &e) != 0) {
                snprintf(why, size, "DXController's layout not set for this game: %s", dxl_err_msg(&e));
                dxl_dxc_rest(w, NULL);
                return -1;
            }
        }
#endif
        return able && multiplayer ? DXL_DXC_MULTIPLAYER : 0;
    }
    if (record(w, &e) != 0) {
        snprintf(why, size, "DXController is off for this game: profile.ini could not keep the player's own: %s",
                 dxl_err_msg(&e));
        free(dir);
        dxl_dxc_rest(w, NULL);
        return -1;
    }
    /* The inis: written by the caller's save, the paths and the console in
     * one file. Settings.json's pad mode after it (dxl_dxc_pad). */
    dxl_ini *sys = dxl_config_ini(w->config);
    char *made = dxl_path_join(dir, "*.u"), *app = dxl_path_join(w->app_data, DXL_DXC_FOLDER);
    char *shipped = dxl_path_join(app, "*.u");
    const char *first[2] = { made, shipped };
    set_paths(sys, first, 2);
    set_or_remove(sys, ENGINE_SECTION, "Console", DXL_DXC_CONSOLE);
    set_or_remove(sys, ENGINE_SECTION, "Root", DXL_DXC_ROOT);
    /* The mod's layout, or a stickless one for a pad with fewer sticks,
     * whatever a start cut short left */
    int sticks = dxl_dxc_sticks();
    write_layout(w, sticks == 0 ? LAYOUT_NO_STICKS : sticks == 1 ? LAYOUT_ONE_STICK : LAYOUT_MOD);
    if (dxl_profile_save(w->profile, &e) != 0) {
        snprintf(why, size, "DXController is off for this game: profile.ini could not keep its layout: %s",
                 dxl_err_msg(&e));
        free(made);
        free(app);
        free(shipped);
        free(dir);
        dxl_dxc_rest(w, NULL);
        return -1;
    }
    free(made);
    free(app);
    free(shipped);
    free(dir);
    return 1;
}

int dxl_dxc_pad(const dxl_dxc_place *w, int saved, dxl_err *err) { return pad_mode(w, saved, err); }

int dxl_dxc_multiplayer(const char *url, const char *words) {
    if (url && *url && *url != '?') return 1;
    if (!words) return 0;
    if (dxl_cmd_param(words, "server") || dxl_stristr(words, "?listen")) return 1;
    /* The original's first word, a URL: an address joins. */
    const char *w = words;
    while (*w == ' ' || *w == '\t') w++;
    size_t n = strcspn(w, " \t?");
    if (!n || *w == '-' || *w == '/' || memchr(w, '=', n)) return 0;
    if (memchr(w, ':', n)) return 1;
    if (n > 3 && !dxl_strnicmp(w + n - 3, ".dx", 3)) return 0;
    return memchr(w, '.', n) != NULL;
}

int dxl_dxc_begin_stick(dxl_ini *system) {
    if (!system) return 0;
    const char *own = dxl_ini_get(system, DXL_DXC_SETTINGS, DXL_DXC_STICK_SCALE);
    if (own) {
        /* A number the engine reads is the player's: its reader's test
         * (DXEngine's DXControllerPad.cpp, SettingsReader::Float), strtod
         * taking something of it and finite, in the C locale the engine
         * sets for itself, whatever this process's. With none -- no value,
         * blanks, words, a number too large -- the engine turns at the
         * mod's own. */
        char *end;
        double number = dxl_strtod_c(own, &end);
        if (end != own && isfinite(number)) return 0;
    }
    dxl_ini_set(system, DXL_DXC_SETTINGS, DXL_DXC_STICK_SCALE, DXL_DXC_STICK_BEGINS);
    return 1;
}
