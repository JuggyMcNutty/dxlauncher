/* GOG's installer given to the game page (screens/firstrun.c): a folder the
 * system's dialog gives that holds no game but GOG's installer of it (the
 * stand-in of tests/inno_writer.h) opens the installer's page, the game to
 * go beside it, into Deus Ex; unpacked as the page does it offscreen, at
 * once, the game is chosen, Your profile next. A folder with neither is no
 * game, as before. */
#include "scratch.h"
#include "inno_writer.h"
#include "screens/shell.h"

static dxl_shell s;

static void test_folder_with_installer(void) {
    const char *home = scratch_dir("unpack");
    dxl_env_set("DXL_HOME", home);
    static dxl_run r;
    dxl_err e;
    CHECK_INT(dxl_session_open(&r.session, NULL, &e), 0);
    dxl_shell_init(&s, "test");
    s.run = &r;
    char *downloads = dxl_path_join(home, "Downloads"), *exe = dxl_path_join(downloads, "setup_deus_ex_goty.exe");
    char *want = dxl_path_join(downloads, "Deus Ex");
    CHECK_INT(dxl_path_mkdirs(downloads), 0);
    CHECK_INT(iw_deus_ex(exe, 0, DXL_FIXTURES "/install/System"), 0);

    s.page = s.pick_page = DXL_PAGE_FIND;
    s.pick_open = 1;
    s.pick_for = DXL_BROWSE_GAME;
    dxl_shell_folder_picked(&s, downloads);
    CHECK(s.has_unpack);
    CHECK_STR(s.unpack_to, want);
    CHECK_INT(s.page, DXL_PAGE_UNPACK);

    CHECK_INT(dxl_installer_unpack(&s.unpack, s.unpack_to, NULL, NULL, &e), 0);
    dxl_shell_unpacked(&s, NULL, 0);
    CHECK(!s.has_unpack);
    CHECK(s.has_chosen);
    if (s.has_chosen) CHECK_STR(s.chosen.root, want);
    CHECK_INT(s.page, DXL_PAGE_IMPORT);

    /* A folder with neither: the message, as before. */
    char *empty = dxl_path_join(home, "Empty");
    CHECK_INT(dxl_path_mkdirs(empty), 0);
    s.page = s.pick_page = DXL_PAGE_FIND;
    s.pick_open = 1;
    dxl_shell_folder_picked(&s, empty);
    CHECK(!s.has_unpack);
    CHECK_INT(s.dialog, DXL_DIALOG_MESSAGE);
    free(empty);
    free(want);
    free(exe);
    free(downloads);
    dxl_shell_free(&s);
    dxl_session_close(&r.session);
}

TEST_MAIN_BEGIN
    RUN(test_folder_with_installer);
TEST_MAIN_END
