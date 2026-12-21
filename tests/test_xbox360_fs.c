/* The console's file system on the host (src/platform/xbox360/fs.c built in
 * here, xsdk's kernel.h the test's: tests/xbox360/xsdk/kernel.h):
 * dxl_fs_replace's new name through game: given by the device path of the
 * running title's folder, as the loader names the title (ExLoadedImageName),
 * which the console takes into another folder; any other name as it is.
 * rename is this file's, a call recorded, not made, its failure and errno
 * passed on. Its own main, not TEST_MAIN_BEGIN, whose runtime folder would
 * be made by the console's dxl_fs_temp_dir, under game:. */
#include <errno.h>
#include <stdio.h>

#include "test.h"

static char renamed_from[1024], renamed_to[1024];
static int renames, rename_errno;

static int test_rename(const char *from, const char *to) {
    renames++;
    snprintf(renamed_from, sizeof renamed_from, "%s", from);
    snprintf(renamed_to, sizeof renamed_to, "%s", to);
    if (rename_errno) {
        errno = rename_errno;
        return -1;
    }
    return 0;
}

#define rename test_rename
#include "platform/xbox360/fs.c"
#undef rename

const char *dxl_test_image_name;

static const char title[] = "\\Device\\Harddisk0\\Partition1\\Apps\\DeusEx\\DXLauncher.xex";

/* dxl_fs_replace(from, to) with the title named image: its result, the
 * name rename was given in renamed_to. */
static int replace(const char *image, const char *from, const char *to) {
    dxl_test_image_name = image;
    renames = 0;
    renamed_from[0] = renamed_to[0] = '\0';
    return dxl_fs_replace(from, to);
}

static void test_game_by_device(void) {
    CHECK_INT(replace(title, "game:/Game/.dxl-unpacking/manual.pdf", "game:/Game/manual.pdf"), 0);
    CHECK_INT(renames, 1);
    CHECK_STR(renamed_from, "game:/Game/.dxl-unpacking/manual.pdf");
    CHECK_STR(renamed_to, "/Device/Harddisk0/Partition1/Apps/DeusEx/Game/manual.pdf");
    /* A folder as a file; the drive's name in any case, as xsdk takes it. */
    replace(title, "game:/Game/.dxl-unpacking/Maps", "Game:/Game/Maps");
    CHECK_STR(renamed_to, "/Device/Harddisk0/Partition1/Apps/DeusEx/Game/Maps");
    /* A title at a drive's root. */
    replace("\\Device\\Mass0\\DXLauncher.xex", "game:/a/b", "game:/b");
    CHECK_STR(renamed_to, "/Device/Mass0/b");
}

static void test_others_as_they_are(void) {
    const char *names[] = {"hdd:/Apps/DeusEx/Game/b", "usb0:/b", "/Device/Mass0/b", "gamedata/b"};
    for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
        CHECK_INT(replace(title, "game:/a/b", names[i]), 0);
        CHECK_STR(renamed_to, names[i]);
    }
    /* No title's name to go by, or one with no folder: game: as it is. */
    replace(NULL, "game:/a/b", "game:/b");
    CHECK_STR(renamed_to, "game:/b");
    replace("DXLauncher.xex", "game:/a/b", "game:/b");
    CHECK_STR(renamed_to, "game:/b");
    replace("\\DXLauncher.xex", "game:/a/b", "game:/b");
    CHECK_STR(renamed_to, "game:/b");
}

static void test_failure_passed_on(void) {
    rename_errno = EACCES;
    errno = 0;
    CHECK_INT(replace(title, "game:/Game/.dxl-unpacking/manual.pdf", "game:/Game/manual.pdf"), -1);
    CHECK_INT(errno, EACCES);
    errno = 0;
    CHECK_INT(replace(title, "hdd:/a/b", "hdd:/b"), -1);
    CHECK_INT(errno, EACCES);
    rename_errno = 0;
}

int dxl_test_failures = 0;
const char *dxl_test_current = "(none)";

int main(void) {
    RUN(test_game_by_device);
    RUN(test_others_as_they_are);
    RUN(test_failure_passed_on);
    if (dxl_test_failures) {
        fprintf(stderr, "%d check(s) failed\n", dxl_test_failures);
        return 1;
    }
    printf("ok\n");
    return 0;
}
