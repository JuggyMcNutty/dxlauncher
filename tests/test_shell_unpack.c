/* GOG's installer given to the game page (screens/firstrun.c), on a branch
 * with no system's folder dialog: the installer's page puts the game into
 * Deus Ex beside it, or another folder the player chose -- into it when it
 * is empty, else into a Deus Ex in it; the installer in --game's folder
 * unpacks there and nowhere else, as the page does it offscreen, at once,
 * the game chosen. */
#include "scratch.h"
#include "inno_writer.h"
#include "screens/shell.h"

static dxl_shell s;

static void test_another_folder(void) {
    const char *home = scratch_dir("unpack-into");
    dxl_env_set("DXL_HOME", home);
    static dxl_run r;
    dxl_err e;
    CHECK_INT(dxl_session_open(&r.session, NULL, &e), 0);
    dxl_shell_init(&s, "test");
    s.run = &r;
    char *downloads = dxl_path_join(home, "Downloads"), *exe = dxl_path_join(downloads, "setup_deus_ex_goty.exe");
    char *games = dxl_path_join(home, "Games"), *want = dxl_path_join(downloads, "Deus Ex");
    CHECK_INT(dxl_path_mkdirs(downloads), 0);
    CHECK_INT(dxl_path_mkdirs(games), 0);
    CHECK_INT(iw_deus_ex(exe, 0, DXL_FIXTURES "/install/System"), 0);

    s.page = DXL_PAGE_WELCOME;                   /* offered where a console offers it */
    dxl_shell_unpack_offer(&s, exe);
    CHECK(!s.unpack_fixed);
    CHECK_INT(s.unpack_back, DXL_PAGE_WELCOME);
    dxl_shell_unpack_into(&s, games);            /* empty: the game into it */
    CHECK_STR(s.unpack_to, games);
    dxl_shell_unpack_into(&s, downloads);        /* the installer's: into Deus Ex there */
    CHECK_STR(s.unpack_to, want);
    CHECK_INT(s.page, DXL_PAGE_UNPACK);
    dxl_shell_unpack_free(&s);

    /* --game's folder, the installer in it: the game there, no other. */
    r.opt.game = downloads;
    dxl_shell_unpack_offer(&s, exe);
    CHECK(s.unpack_fixed);
    CHECK_STR(s.unpack_to, downloads);
    dxl_shell_unpack_into(&s, games);
    CHECK_STR(s.unpack_to, downloads);
    CHECK_INT(dxl_installer_unpack(&s.unpack, s.unpack_to, NULL, NULL, &e), 0);
    dxl_shell_unpacked(&s, NULL, 0);
    CHECK(s.has_chosen);
    if (s.has_chosen) CHECK_STR(s.chosen.root, downloads);
    r.opt.game = NULL;
    free(want);
    free(games);
    free(exe);
    free(downloads);
    dxl_shell_free(&s);
    dxl_session_close(&r.session);
}

TEST_MAIN_BEGIN
    RUN(test_another_folder);
TEST_MAIN_END
