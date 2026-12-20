/* PortMaster's entry, ports/portmaster/package/Deus Ex.sh, run as PortMaster
 * runs it: against a ports folder of the test's own, and a PortMaster folder
 * whose control.txt gives the helpers a port's script calls (get_controls,
 * pm_message, pm_platform_helper, pm_finish) as stand-ins that write down
 * what they were asked; gptokeyb2 and the launcher are stand-ins that do the
 * same. PortMaster-New's rules for the file itself are checked too: its
 * standard header, LF endings, committed 644. */
#include "test.h"
#include "scratch.h"
#include "platform/process.h"

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef DXL_PM_SCRIPT
#define DXL_PM_SCRIPT "Deus Ex.sh"
#endif

static char *top, *gamedir, *said;
/* What control.txt says of the device's sticks, or NULL for nothing */
static const char *sticks_line;

static char *read_all(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return dxl_xstrdup("");
    static char buf[65536];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = '\0';
    return dxl_xstrdup(buf);
}

static void program(const char *dir, const char *name, const char *text) {
    scratch_write(dir, name, text);
    char *p = scratch_path(dir, name);
    chmod(p, 0755);
    free(p);
}

/* Where a port's script looks first for PortMaster: neither may be on the
 * machine the test runs on, or the script would take that folder. */
static int portmaster_here(void) {
    return dxl_path_exists("/opt/system/Tools/PortMaster") || dxl_path_exists("/opt/tools/PortMaster");
}

static void setup(void) {
    top = dxl_xstrdup(scratch_dir("pmscript"));
    char *ports = scratch_path(top, "roms/ports");
    gamedir = scratch_path(top, "roms/ports/deusex");
    said = scratch_path(top, "said");
    dxl_fs_mkdir(gamedir);
    char *script = read_all(DXL_PM_SCRIPT);
    scratch_write(ports, "Deus Ex.sh", script);
    free(script);
    /* PortMaster's folder where the script looks third, $XDG_DATA_HOME's;
     * control.txt's directory is the ports' parent without its leading /.
     * scratch_path makes the folders on the way, never the last: PortMaster/
     * is made here. */
    char *xdg = scratch_path(top, "xdg");
    char *pm = scratch_path(top, "xdg/PortMaster");
    dxl_fs_mkdir(pm);
    char control[4096];
    snprintf(control, sizeof control,
             "directory=\"%s/roms\"\n"
             "CFW_NAME=test\n"
             "GPTOKEYB2=\"%s/gptokeyb2\"\n"
             "get_controls() { sdl_controllerconfig='03000000test,Test pad,a:b0'; }\n"
             "pm_message() { echo \"pm_message: $*\" >> \"$DXL_TEST_SAID\"; }\n"
             "pm_platform_helper() { echo \"pm_platform_helper: $*\" >> \"$DXL_TEST_SAID\"; }\n"
             "pm_finish() { echo pm_finish >> \"$DXL_TEST_SAID\"; }\n"
             "%s",
             top[0] == '/' ? top + 1 : top, pm, sticks_line ? sticks_line : "");
    scratch_write(pm, "control.txt", control);
    program(pm, "gptokeyb2", "#!/bin/sh\necho \"gptokeyb2: $*\" >> \"$DXL_TEST_SAID\"\n");
    /* The launcher: what it was given and where, and whether the programs it
     * starts may run (a zip's extraction drops their bits); its lines in one
     * write, so that gptokeyb2's, written as it starts, never falls among
     * them. */
    program(gamedir, "deusex.aarch64",
            "#!/bin/sh\n"
            "said=\"launcher: $*\n"
            "cwd: $(pwd)\n"
            "home: $DXL_HOME\n"
            "libs: ${LD_LIBRARY_PATH%%:*}\n"
            "pad: $SDL_GAMECONTROLLERCONFIG\n"
            "sticks: $DXL_PAD_STICKS\n"
            "\"\n"
            "[ -x DXEngine ] && [ -x dxl-cli ] && said=\"${said}programs: runnable\n"
            "\"\n"
            "printf '%s' \"$said\" >> \"$DXL_TEST_SAID\"\n");
    scratch_write(gamedir, "DXEngine", "");
    scratch_write(gamedir, "dxl-cli", "");
    setenv("XDG_DATA_HOME", xdg, 1);
    setenv("DXL_TEST_SAID", said, 1);
    free(ports);
    free(xdg);
    free(pm);
}

static void teardown(void) {
    scratch_remove(top);
    free(top);
    free(gamedir);
    free(said);
}

/* PortMaster runs a port's script with bash. */
static int run(void) {
    char *sh = scratch_path(top, "roms/ports/Deus Ex.sh");
    char *argv[] = { "/bin/bash", sh, NULL };
    char out[16384];
    int status = -1;
    dxl_err e;
    int rc = dxl_run_capture(argv, 10000, out, sizeof out, NULL, 0, &status, &e);
    free(sh);
    return rc != 0 ? -1 : status;
}

/* What the stand-ins wrote; gptokeyb2's runs in the background, so its line
 * is waited for, 5 s at most. */
static char *said_all(void) {
    char *got = NULL;
    for (int i = 0; i < 50; i++) {
        free(got);
        got = read_all(said);
        if (strstr(got, "gptokeyb2: ")) break;
        usleep(100000);
    }
    return got;
}

static void check_started(const char *got, const char *sticks) {
    char want[4096];
    snprintf(want, sizeof want,
             "launcher: --game=%s/gamedata\n"
             "cwd: %s\n"
             "home: %s/conf\n"
             "libs: %s/libs.aarch64\n"
             "pad: 03000000test,Test pad,a:b0\n"
             "sticks: %s\n"
             "programs: runnable\n",
             gamedir, gamedir, gamedir, gamedir, sticks);
    CHECK(strstr(got, want) != NULL);
    CHECK(strstr(got, "gptokeyb2: DXEngine\n") != NULL);
    char helper[1200];
    snprintf(helper, sizeof helper, "pm_platform_helper: %s/deusex.aarch64\n", gamedir);
    CHECK(strstr(got, helper) != NULL);
    const char *started = strstr(got, "launcher: "), *finished = strstr(got, "pm_finish\n");
    CHECK(started && finished && finished > started);
}

/* PortMaster-New's rules for the file: the standard header, LF endings
 * (CRLF gives a black screen and no log), pm_finish last, committed 644. */
static void test_file(void) {
    char *s = read_all(DXL_PM_SCRIPT);
    CHECK(strncmp(s, "#!/bin/bash\n", 12) == 0);
    CHECK(strchr(s, '\r') == NULL);
    CHECK(strstr(s, "\nsource \"$controlfolder/control.txt\"\n") != NULL);
    CHECK(strstr(s, "\n[ -f \"${controlfolder}/mod_${CFW_NAME}.txt\" ] && source \"${controlfolder}/mod_${CFW_NAME}.txt\"\n") != NULL);
    CHECK(strstr(s, "\nget_controls\n") != NULL);
    /* The firmwares' own tools, not GNU's: spruceOS's find is busybox
     * 1.27.2's, which has -ipath but no -quit (an unknown option there ends
     * the search with nothing found, and the game reads as missing). */
    CHECK(strstr(s, "-quit") == NULL);
    size_t n = strlen(s);
    CHECK(n > 11 && strcmp(s + n - 11, "\npm_finish\n") == 0);
    free(s);
    struct stat st;
    CHECK_INT(stat(DXL_PM_SCRIPT, &st), 0);
    CHECK_INT((int)(st.st_mode & 0111), 0);
}

/* No game in gamedata: PortMaster's message says where it goes, and
 * nothing starts. */
static void test_no_game(void) {
    setup();
    CHECK_INT(portmaster_here(), 0);
    CHECK_INT(run(), 1);
    char *got = read_all(said);
    CHECK(strncmp(got, "pm_message: ", 12) == 0);
    CHECK(strstr(got, "ports/deusex/gamedata") != NULL);
    CHECK(strstr(got, "launcher: ") == NULL);
    CHECK(strstr(got, "gptokeyb2: ") == NULL);
    free(got);
    teardown();
}

/* No game in gamedata but GOG's installer of it, in any case: the launcher
 * started with gamedata as for the game, its first run offering to unpack
 * the game there; no message. */
static void test_installer_only(void) {
    setup();
    CHECK_INT(portmaster_here(), 0);
    scratch_write(gamedir, "gamedata/SETUP_DEUS_EX_GOTY_1.112fm(revision_1.6.3.0)_(51757).exe", "x");
    CHECK_INT(run(), 0);
    char *got = said_all();
    CHECK(strstr(got, "pm_message: ") == NULL);
    check_started(got, "2");
    free(got);
    teardown();
}

/* The game in gamedata: the launcher started in the port's folder with it,
 * its home in conf, the package's libraries first, the firmware's pad
 * mapping; gptokeyb2 watching the engine for Select+Start; pm_finish after
 * the launcher has ended. */
static void test_plays(void) {
    setup();
    CHECK_INT(portmaster_here(), 0);
    scratch_write(gamedir, "gamedata/System/DeusEx.u", "u");
    CHECK_INT(run(), 0);
    char *got = said_all();
    check_started(got, "2");
    free(got);
    teardown();
}

/* PortMaster's ANALOG_STICKS handed to the launcher as DXL_PAD_STICKS, which
 * picks the mod's layout for a pad with fewer sticks: none and one as given;
 * a firmware that says nothing of them, two. */
static void test_sticks(void) {
    const char *lines[] = { "ANALOG_STICKS=0\n", "ANALOG_STICKS=1\n", "ANALOG_STICKS=2\n" };
    const char *want[] = { "0", "1", "2" };
    for (int i = 0; i < 3; i++) {
        sticks_line = lines[i];
        setup();
        scratch_write(gamedir, "gamedata/System/DeusEx.u", "u");
        CHECK_INT(run(), 0);
        char *got = said_all();
        check_started(got, want[i]);
        free(got);
        teardown();
    }
    sticks_line = NULL;
}

/* A copy whose names a tool lower-cased, on a file system that minds case
 * (ROCKNIX's ext4): found all the same. */
static void test_lower_case(void) {
    setup();
    CHECK_INT(portmaster_here(), 0);
    scratch_write(gamedir, "gamedata/system/deusex.u", "u");
    CHECK_INT(run(), 0);
    char *got = said_all();
    check_started(got, "2");
    free(got);
    teardown();
}

TEST_MAIN_BEGIN
    RUN(test_file);
    RUN(test_no_game);
    RUN(test_installer_only);
    RUN(test_plays);
    RUN(test_sticks);
    RUN(test_lower_case);
TEST_MAIN_END
