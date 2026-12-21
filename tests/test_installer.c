/* core/installer.h: GOG's installer of a stand-in Deus Ex (tests/inno_writer.h)
 * unpacked -- {app}'s files and GOG's parts put together, none of the
 * installer's own, Windows' or the redistributables -- into a folder made
 * for it, and into the one the installer is in; refused into one holding a
 * game or a folder of the game's; stopped halfway, or damaged, nothing of
 * the game left; a move up into the folder failing after others, those put
 * back. Another publisher's installer has no parts taken; another
 * game's, and one with a path out of the folder, are refused;
 * dxl_installer_list finds GOG's by their names. With --gog, GOG's own
 * installers of Deus Ex, the player's, in DXL_GOG_INSTALLERS: each unpacked
 * and checked as an install; a skip (77) where none is. */
#include "test.h"
#include "core/install.h"
#include "core/installer.h"
#include "core/paths.h"
#include "inno_writer.h"

#ifndef _WIN32
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#ifndef DXL_GOG_INSTALLERS
#define DXL_GOG_INSTALLERS "reference"
#endif

static char dir[512];

static void scratch(void) {
    snprintf(dir, sizeof dir, "%s/dxl-test-installer-%ld", dxl_test_tmp(), dxl_os_pid());
    dxl_fs_remove_tree(dir);
    dxl_path_mkdirs(dir);
}

/* dir/rel, in buf. */
static const char *at(char *buf, size_t size, const char *rel) {
    snprintf(buf, size, "%s/%s", dir, rel);
    return buf;
}

/* Whether path holds n bytes, want's. */
static int holds(const char *path, const uint8_t *want, size_t n) {
    size_t len = 0;
    char *got = slurp(path, &len);
    int same = got && len == n && !memcmp(got, want, n);
    free(got);
    return same;
}

static int last_told;
static int told(void *ctx, int files, int files_total, long long bytes, long long bytes_total) {
    (void)ctx;
    last_told = files == files_total && bytes == bytes_total;
    return 0;
}

static int stop_at_half(void *ctx, int files, int files_total, long long bytes, long long bytes_total) {
    (void)ctx, (void)files, (void)files_total;
    return bytes > bytes_total / 2;
}

static void test_unpack(void) {
    iw_file game[IW_DEUS_EX_FILES];
    iw_deus_ex_files(game, NULL);
    for (int lz = 0; lz < 2; lz++) {
        char exe[600], dest[600], p[700], want[800];
        scratch();
        CHECK_INT(iw_deus_ex(at(exe, sizeof exe, "setup_deus_ex_goty.exe"), lz, NULL), 0);
        dxl_installer in;
        dxl_err e;
        CHECK_INT(dxl_installer_open(exe, &in, &e), 0);
        CHECK_INT(in.files, 11);   /* the 14 less the redistributable, the installer's and Windows' */
        CHECK_INT(in.bytes, 6 + 3 * 60 + 100003);

        /* Into a folder not there: made, the game in it whole. */
        at(dest, sizeof dest, "Deus Ex");
        last_told = 0;
        CHECK_INT(dxl_installer_unpack(&in, dest, told, NULL, &e), 0);
        CHECK(last_told);
        CHECK(holds(at(p, sizeof p, "Deus Ex/Music/Song.umx"), game[9].bytes, game[9].size));
        CHECK(holds(at(p, sizeof p, "Deus Ex/System/Engine.u"), game[7].bytes, 60));
        CHECK(holds(at(p, sizeof p, "Deus Ex/System/DeusEx.exe"), (const uint8_t *)"x", 1));
        CHECK_INT(dxl_path_size(at(p, sizeof p, "Deus Ex/Help/ReadMe.htm")), 0);
        CHECK(!dxl_path_exists(at(p, sizeof p, "Deus Ex/__redist")));
        CHECK(!dxl_path_exists(at(p, sizeof p, "Deus Ex/tmp")));
        CHECK(!dxl_path_exists(at(p, sizeof p, "Deus Ex/.dxl-unpacking")));
        dxl_install got;
        dxl_install_check(dest, &got);
        CHECK(got.ok);
        dxl_install_free(&got);

        /* Again into it: refused, it holds the game. */
        CHECK_INT(dxl_installer_unpack(&in, dest, NULL, NULL, &e), -1);
        snprintf(want, sizeof want, "%s holds a game already", dest);
        CHECK_STR(dxl_err_msg(&e), want);

        /* Into the folder the installer is in, as PortMaster's gamedata:
         * the installer kept beside the game. */
        char gamedata[600], copy[700];
        at(gamedata, sizeof gamedata, "gamedata");
        dxl_path_mkdirs(gamedata);
        snprintf(copy, sizeof copy, "%s/setup_deus_ex_goty.exe", gamedata);
        CHECK_INT(dxl_path_copy(exe, copy, &e), 0);
        CHECK_INT(dxl_installer_unpack(&in, gamedata, NULL, NULL, &e), 0);
        CHECK(dxl_path_size(copy) > 0);
        CHECK(holds(at(p, sizeof p, "gamedata/Music/Song.umx"), game[9].bytes, game[9].size));

        /* A folder with a Maps of its own: refused, nothing written. */
        char maps[600];
        at(maps, sizeof maps, "maps");
        dxl_path_mkdirs(at(p, sizeof p, "maps/maps"));
        CHECK_INT(dxl_installer_unpack(&in, maps, NULL, NULL, &e), -1);
        snprintf(want, sizeof want, "%s has a Maps of its own already: the game's would take its place", maps);
        CHECK_STR(dxl_err_msg(&e), want);
        CHECK(!dxl_path_exists(at(p, sizeof p, "maps/System")));

        /* Stopped halfway: nothing left, the folder it made gone. */
        CHECK_INT(dxl_installer_unpack(&in, at(p, sizeof p, "stopped"), stop_at_half, NULL, &e), 1);
        CHECK(!dxl_path_exists(p));
        dxl_installer_free(&in);
    }
    dxl_fs_remove_tree(dir);
}

#ifndef _WIN32
/* The staged folder read last, made read only as the last file is written:
 * a folder that forbids writes in it cannot go to another folder, its ".."
 * to change (rename(2)); those read before it are moved first. */
static char locked[700];
static int before_locked;
static int lock_last(void *ctx, int files, int files_total, long long bytes, long long bytes_total) {
    const char *stage = ctx;
    (void)bytes, (void)bytes_total;
    if (files != files_total) return 0;
    DIR *d = opendir(stage);
    struct dirent *e;
    int seen = 0;
    locked[0] = 0;
    while (d && (e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        before_locked = seen++;
        snprintf(locked, sizeof locked, "%s/%s", stage, e->d_name);
    }
    if (d) closedir(d);
    if (locked[0]) chmod(locked, 0555);
    return 0;
}

/* A move up that fails after others: those put back, none of the game in
 * the folder, the installer kept, the failure said. Not as root, whom no
 * mode stops. */
static void test_move_failed(void) {
    if (geteuid() == 0) {
        printf("  as root, whom no mode stops: not run\n");
        return;
    }
    char gamedata[600], exe[700], stage[700], p[700];
    scratch();
    at(gamedata, sizeof gamedata, "gamedata");
    dxl_path_mkdirs(gamedata);
    snprintf(exe, sizeof exe, "%s/setup_deus_ex_goty.exe", gamedata);
    snprintf(stage, sizeof stage, "%s/.dxl-unpacking", gamedata);
    CHECK_INT(iw_deus_ex(exe, 1, NULL), 0);
    dxl_installer in;
    dxl_err e;
    CHECK_INT(dxl_installer_open(exe, &in, &e), 0);
    before_locked = 0;
    CHECK_INT(dxl_installer_unpack(&in, gamedata, lock_last, stage, &e), -1);
    CHECK(before_locked > 0);
    CHECK(strstr(dxl_err_msg(&e), "could not be moved into") != NULL);
    const char *tops[] = { "System", "Maps", "Music", "Help" };
    for (size_t i = 0; i < sizeof tops / sizeof *tops; i++) {
        snprintf(p, sizeof p, "%s/%s", gamedata, tops[i]);
        CHECK(!dxl_path_exists(p));
    }
    CHECK(dxl_path_size(exe) > 0);
    if (locked[0]) chmod(locked, 0755);
    dxl_installer_free(&in);
    dxl_fs_remove_tree(dir);
}
#endif

/* Another publisher's: GOG's parts are no one's, its {app} files alone
 * taken. */
static void test_not_gog(void) {
    iw_file game[IW_DEUS_EX_FILES];
    size_t n = iw_deus_ex_files(game, NULL);
    iw_setup s = { "Inno Setup Setup Data (6.0.0) (u)", DXL_INNO_V(6, 0, 0, 0), "Deus Ex GOTY", "Somebody", 0 };
    char exe[600];
    scratch();
    CHECK_INT(iw_write(at(exe, sizeof exe, "other.exe"), &s, game, n), 0);
    dxl_installer in;
    dxl_err e;
    CHECK_INT(dxl_installer_open(exe, &in, &e), 0);
    CHECK_INT(in.files, 7);
    dxl_installer_free(&in);
    dxl_fs_remove_tree(dir);
}

/* No System\DeusEx.exe: another game's. A file that would go above the
 * folder: refused before anything is written. */
static void test_refused(void) {
    static const uint8_t x[1] = { 'x' };
    iw_setup s = { "Inno Setup Setup Data (6.0.0) (u)", DXL_INNO_V(6, 0, 0, 0), "Another Game", "GOG.com", 0 };
    const iw_file other[] = { { "{app}\\Game.exe", x, 1, 0 } };
    const iw_file evil[] = { { "{app}\\System\\DeusEx.exe", x, 1, 0 }, { "..\\..\\.bashrc", x, 1, 1 } };
    char exe[600];
    dxl_installer in;
    dxl_err e;
    scratch();
    CHECK_INT(iw_write(at(exe, sizeof exe, "another.exe"), &s, other, 1), 0);
    CHECK_INT(dxl_installer_open(exe, &in, &e), -1);
    CHECK_STR(dxl_err_msg(&e), "it is not Deus Ex's: there is no System\\DeusEx.exe in it");
    CHECK_INT(iw_write(at(exe, sizeof exe, "evil.exe"), &s, evil, 2), 0);
    CHECK_INT(dxl_installer_open(exe, &in, &e), -1);
    CHECK_STR(dxl_err_msg(&e), "a file of it would go outside the game's folder: ..\\..\\.bashrc");
    dxl_fs_remove_tree(dir);
}

/* A byte of a part's stream changed: the unpack fails on it, saying which,
 * and leaves nothing. */
static void test_damaged(void) {
    char exe[600], dest[600];
    scratch();
    CHECK_INT(iw_deus_ex(at(exe, sizeof exe, "damaged.exe"), 0, NULL), 0);
    FILE *f = fopen(exe, "r+b");
    fseek(f, -5000, SEEK_END);
    int c = fgetc(f);
    fseek(f, -5000, SEEK_END);
    fputc(c ^ 0x55, f);
    fclose(f);
    dxl_installer in;
    dxl_err e;
    CHECK_INT(dxl_installer_open(exe, &in, &e), 0);
    CHECK_INT(dxl_installer_unpack(&in, at(dest, sizeof dest, "damaged"), NULL, NULL, &e), -1);
    CHECK_STR(dxl_err_msg(&e), "it is damaged: a part of Music/Song.umx: the zlib stream is damaged (incorrect data check)");
    CHECK(!dxl_path_exists(dest));
    dxl_installer_free(&in);
    dxl_fs_remove_tree(dir);
}

/* GOG's by their names, in any case, sorted; nothing else, no folder. */
static void test_list(void) {
    static const char *const names[] = { "setup_deus_ex_goty_1.112fm_(10917).exe", "SETUP_DEUS_EX_2.0.0.6.EXE",
                                         "setup_deus_ex.exe.part", "setup_other_game.exe", "deus_ex.exe" };
    char p[700];
    scratch();
    for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
        FILE *f = fopen(at(p, sizeof p, names[i]), "wb");
        fputc('x', f);
        fclose(f);
    }
    dxl_path_mkdirs(at(p, sizeof p, "setup_deus_ex_folder.exe"));
    char *got[8];
    int n = dxl_installer_list(dir, got, 8);
    CHECK_INT(n, 2);
    if (n == 2) {
        CHECK_STR(dxl_path_basename(got[0]), "SETUP_DEUS_EX_2.0.0.6.EXE");
        CHECK_STR(dxl_path_basename(got[1]), "setup_deus_ex_goty_1.112fm_(10917).exe");
    }
    for (int i = 0; i < n; i++) free(got[i]);
    CHECK_INT(dxl_installer_list(at(p, sizeof p, "none"), got, 8), 0);
    dxl_fs_remove_tree(dir);
}

/* The room asked before anything is written: the game's bytes, no fewer;
 * and the volume's free bytes told. */
static void test_fits(void) {
    char exe[700], dest[700], want[1400];
    scratch();
    CHECK_INT(iw_deus_ex(at(exe, sizeof exe, "setup_deus_ex.exe"), 0, NULL), 0);
    at(dest, sizeof dest, "Deus Ex");
    dxl_installer in;
    dxl_err e;
    CHECK_INT(dxl_installer_open(exe, &in, &e), 0);
    CHECK_INT(dxl_installer_fits(&in, dest, in.bytes, &e), 0);
    CHECK_INT(dxl_installer_fits(&in, dest, in.bytes - 1, &e), -1);
    snprintf(want, sizeof want, "there is not room for it in %s: 0 MB are free there, and the game's files are 1 MB",
             dest);
    CHECK_STR(dxl_err_msg(&e), want);
    unsigned long long room = 0;
    CHECK_INT(dxl_fs_free_space(dir, &room), 0);
    CHECK(room > 0);
    CHECK_INT(dxl_fs_free_space(dest, &room), -1);   /* not there yet */
    dxl_installer_free(&in);
    dxl_fs_remove_tree(dir);
}

/* A folder the player chose: the game into it when it is empty, else into
 * Deus Ex in it. */
static void test_dest_in(void) {
    char p[700], want[700];
    scratch();
    char *got = dxl_installer_dest_in(dir);
    CHECK_STR(got, dir);
    free(got);
    FILE *f = fopen(at(p, sizeof p, "notes.txt"), "wb");
    fclose(f);
    got = dxl_installer_dest_in(dir);
    CHECK_STR(got, at(want, sizeof want, "Deus Ex"));
    free(got);
    dxl_fs_remove_tree(dir);
}

/* GOG's own: each unpacked whole and its build known. */
static void test_gog(void) {
    char *exes[8];
    int n = dxl_installer_list(DXL_GOG_INSTALLERS, exes, 8);
    if (!n) {
        SKIP_PART("no setup_deus_ex*.exe in " DXL_GOG_INSTALLERS);
        return;
    }
    for (int i = 0; i < n; i++) {
        dxl_installer in;
        dxl_err e;
        char dest[600];
        scratch();
        snprintf(dest, sizeof dest, "%s/Deus Ex", dir);
        int opened = dxl_installer_open(exes[i], &in, &e) == 0;
        printf("  %s: %s\n", dxl_path_basename(exes[i]), opened ? in.inno.version : dxl_err_msg(&e));
        CHECK(opened);
        if (opened) {
            printf("  %s %s, %zu files, %llu bytes\n", in.inno.app_name ? in.inno.app_name : "?",
                   in.inno.app_version ? in.inno.app_version : "", in.files, (unsigned long long)in.bytes);
            CHECK(in.inno.gog);
            int rc = dxl_installer_unpack(&in, dest, NULL, NULL, &e);
            if (rc) printf("  %s\n", dxl_err_msg(&e));
            CHECK_INT(rc, 0);
            dxl_install got;
            dxl_install_check(dest, &got);
            CHECK(got.ok);
            if (got.ok) printf("  Deus Ex %s (%s)\n", got.build->version, got.build->edition);
            dxl_install_free(&got);
            dxl_installer_free(&in);
        }
        free(exes[i]);
        dxl_fs_remove_tree(dir);
    }
}

TEST_MAIN_BEGIN
    if (argc > 1 && !strcmp(argv[1], "--gog")) {
        RUN(test_gog);
    } else {
        RUN(test_unpack);
#ifndef _WIN32
        RUN(test_move_failed);
#endif
        RUN(test_not_gog);
        RUN(test_refused);
        RUN(test_damaged);
        RUN(test_list);
        RUN(test_fits);
        RUN(test_dest_in);
    }
TEST_MAIN_END
