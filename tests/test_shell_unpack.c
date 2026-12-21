/* GOG's installer given to the game page (screens/firstrun.c): a folder the
 * system's dialog gives that holds no game but GOG's installer of it (the
 * stand-in of tests/inno_writer.h) opens the installer's page, the game to
 * go beside it, into Deus Ex; unpacked as the page does it offscreen, at
 * once, the game is chosen, Your profile next; offered again, the game
 * already there, that copy at once. A folder with neither is no
 * game, as before. Another folder takes the game, or a Deus Ex in it; the
 * installer in --game's folder unpacks there and nowhere else. */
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
    CHECK_INT(s.unpack_back, DXL_PAGE_FIND);

    CHECK_INT(dxl_installer_unpack(&s.unpack, s.unpack_to, NULL, NULL, &e), 0);
    dxl_shell_unpacked(&s, NULL, 0);
    CHECK(!s.has_unpack);
    CHECK(s.has_chosen);
    if (s.has_chosen) CHECK_STR(s.chosen.root, want);
    CHECK_INT(s.page, DXL_PAGE_IMPORT);

    /* Offered again, Deus Ex already where it would go: that copy chosen at
     * once, the launcher saying so. */
    char shown[1024], said[1200];
    snprintf(said, sizeof said, "Deus Ex is already in %s: that copy is used.",
             dxl_shell_tilde(want, shown, sizeof shown));
    s.page = DXL_PAGE_FIND;
    s.toast_count = 0;
    dxl_shell_unpack_offer(&s, exe);
    CHECK(!s.has_unpack);
    CHECK_INT(s.page, DXL_PAGE_IMPORT);
    CHECK(s.has_chosen);
    if (s.has_chosen) CHECK_STR(s.chosen.root, want);
    CHECK_INT(s.toast_count, 1);
    if (s.toast_count == 1) CHECK_STR(s.toasts[0].text, said);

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
    dxl_fs_remove_tree(home);
}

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
    dxl_fs_remove_tree(home);
}

TEST_MAIN_BEGIN
    RUN(test_folder_with_installer);
    RUN(test_another_folder);
TEST_MAIN_END
