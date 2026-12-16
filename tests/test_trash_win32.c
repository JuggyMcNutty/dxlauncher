/* What the launcher deletes of the player's, into Windows' Recycle Bin
 * (platform/win32/trash.c): gone from where it was, never put back by the
 * launcher; several at once, all of them or none; a Recycle Bin that stops
 * part way said as such, its question owned by the launcher's window
 * (bugs.md LPORT.14). Under Wine the Recycle Bin is the desktop's trash:
 * port.sh gives the tests a scratch one. */
#include "test.h"
#include "scratch.h"
#include "platform/os.h"
#include "platform/trash.h"
#include "platform/win32/internal.h"

#include <shellapi.h>

static void test_trash(void) {
    char *dir = dxl_xstrdup(scratch_dir("trash"));
    scratch_write(dir, "stuff/Save0001/SaveInfo.dxs", "info");
    scratch_write(dir, "stuff/a file", "a");
    char *save = scratch_path(dir, "stuff/Save0001"), *file = scratch_path(dir, "stuff/a file");
    CHECK_INT(dxl_trash_can(save, NULL), 1);
    char name[256] = "unchanged";
    CHECK_INT(dxl_trash(save, NULL, name, sizeof name, NULL), 0);
    CHECK_STR(name, "");   /* the Recycle Bin says nothing back */
    CHECK(!scratch_exists(dir, "stuff/Save0001"));
    CHECK_INT(dxl_trash(file, NULL, NULL, 0, NULL), 0);
    CHECK(!scratch_exists(dir, "stuff/a file"));
    /* Put back from the Recycle Bin, not by the launcher. */
    dxl_err e;
    CHECK_INT(dxl_trash_undo(NULL, "Save0001", save, &e), -1);
    /* What is not there stays not there. */
    CHECK_INT(dxl_trash(save, NULL, NULL, 0, &e), -1);
    CHECK_INT(dxl_trash_can("C:/nonexistent/dxl", NULL), 0);
    free(save);
    free(file);
    scratch_remove(dir);
    free(dir);
}

/* Several at once: each moved aside and back first, and when one cannot
 * be, those moved put back and nothing gone; then all of them, each by its
 * own name, as the Recycle Bin restores it. */
static void test_trash_all(void) {
    char *dir = dxl_xstrdup(scratch_dir("trash-all"));
    scratch_write(dir, "a/x", "a");
    scratch_write(dir, "b/y", "b");
    char *a = scratch_path(dir, "a"), *b = scratch_path(dir, "b");
    char *paths[] = { a, b };
    /* b's way aside taken by a folder already there. */
    char aside[64];
    snprintf(aside, sizeof aside, "b.deleting-%ld/z", dxl_os_pid());
    scratch_write(dir, aside, "z");
    dxl_err e;
    CHECK_INT(dxl_trash_all(paths, 2, NULL, &e), -1);
    CHECK(strstr(dxl_err_msg(&e), "nothing was deleted") != NULL);
    CHECK(scratch_exists(dir, "a/x"));
    CHECK(scratch_exists(dir, "b/y"));
    char a_aside[64];
    snprintf(a_aside, sizeof a_aside, "a.deleting-%ld", dxl_os_pid());
    CHECK(!scratch_exists(dir, a_aside));

    *strrchr(aside, '/') = '\0';
    char *taken = scratch_path(dir, aside);
    scratch_remove(taken);
    CHECK_INT(dxl_trash_all(paths, 2, NULL, &e), 0);
    CHECK(!scratch_exists(dir, "a"));
    CHECK(!scratch_exists(dir, "b"));
    CHECK(!scratch_exists(dir, a_aside));
    free(taken);
    free(a);
    free(b);
    scratch_remove(dir);
    free(dir);
}

/* A Recycle Bin that takes the first of what it is asked and stops at the
 * second, as the shell does at an item that fails: the owner it was given
 * kept. */
static HWND g_owner;
static int g_asked;

static int take_first(SHFILEOPSTRUCTW *op) {
    g_asked++;
    g_owner = op->hwnd;
    char *first = dxl_u8(op->pFrom, 1);
    scratch_remove(first);
    free(first);
    return ERROR_ACCESS_DENIED;
}

static void test_trash_part(void) {
    char *dir = dxl_xstrdup(scratch_dir("trash-part"));
    scratch_write(dir, "a/x", "a");
    scratch_write(dir, "b/y", "b");
    char *a = scratch_path(dir, "a"), *b = scratch_path(dir, "b");
    char *paths[] = { a, b };
    /* The launcher's window, as SDL's is: top-level and shown. */
    WNDCLASSW wc = { .lpfnWndProc = DefWindowProcW, .hInstance = GetModuleHandleW(NULL),
                     .lpszClassName = L"dxl-test-trash" };
    RegisterClassW(&wc);
    HWND w = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, NULL, NULL, wc.hInstance,
                             NULL);
    if (w) ShowWindow(w, SW_SHOWNOACTIVATE);
    dxl_trash_test_op = take_first;
    dxl_err e;
    CHECK_INT(dxl_trash_all(paths, 2, NULL, &e), -1);
    dxl_trash_test_op = NULL;
    CHECK_INT(g_asked, 1);
    CHECK(!scratch_exists(dir, "a"));
    CHECK(scratch_exists(dir, "b/y"));
    CHECK(strstr(dxl_err_msg(&e), "took 1 of 2") != NULL);
    CHECK(strstr(dxl_err_msg(&e), "/b stays") != NULL);
    if (w) CHECK(g_owner == w);
    else printf("  no window could be made: its owner not tried\n");
    if (w) DestroyWindow(w);
    free(a);
    free(b);
    scratch_remove(dir);
    free(dir);
}

/* A Recycle Bin that takes all it is asked, counted. */
static int take_all(SHFILEOPSTRUCTW *op) {
    g_asked++;
    for (const wchar_t *p = op->pFrom; *p; p += wcslen(p) + 1) {
        char *u = dxl_u8(p, 1);
        scratch_remove(u);
        free(u);
    }
    return 0;
}

#define POLICIES L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer"

/* A DWORD value set under the user's key, made at need; 1 when the key
 * was made, for its removal after. */
static int set_dword(const wchar_t *key, const wchar_t *value, DWORD v) {
    HKEY k;
    DWORD made = 0;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, key, 0, NULL, 0, KEY_SET_VALUE, NULL, &k, &made) != ERROR_SUCCESS)
        return -1;
    RegSetValueExW(k, value, 0, REG_DWORD, (const BYTE *)&v, sizeof v);
    RegCloseKey(k);
    return made == REG_CREATED_NEW_KEY;
}

static void unset_dword(const wchar_t *key, const wchar_t *value, int made) {
    RegDeleteKeyValueW(HKEY_CURRENT_USER, key, value);
    if (made == 1) RegDeleteKeyW(HKEY_CURRENT_USER, key);
}

/* The Recycle Bin off -- for every drive by the policy, or for the drive
 * by its own setting -- takes nothing, and the shell would delete for good
 * asking nothing; nor does one smaller than what is to go: nothing goes
 * but by the player's yes to that, the Recycle Bin never asked (bugs.md
 * LPORT.32). */
static void test_trash_off(void) {
    char *dir = dxl_xstrdup(scratch_dir("trash-off"));
    scratch_write(dir, "a/x", "a");
    scratch_write(dir, "b/y", "b");
    char *a = scratch_path(dir, "a"), *b = scratch_path(dir, "b");
    char *paths[] = { a, b };
    g_asked = 0;
    dxl_trash_test_op = take_all;
    int made = set_dword(POLICIES, L"NoRecycleFiles", 1);
    CHECK(made >= 0);
    dxl_err e;
    char why[600];
    CHECK_INT(dxl_trash_can(a, NULL), 0);
    CHECK_INT(dxl_trash(a, NULL, NULL, 0, &e), -1);
    CHECK(strstr(dxl_err_msg(&e), "a policy keeps the Recycle Bin off") != NULL);
    CHECK_INT(dxl_trash_all(paths, 2, NULL, &e), -1);
    CHECK_INT(dxl_trash_or_delete(paths, 2, NULL, 0, why, sizeof why, &e), DXL_TRASH_NONE);
    CHECK(strstr(why, "/a: a policy keeps the Recycle Bin off") != NULL);
    CHECK(strstr(why, "\n") != NULL);
    CHECK(scratch_exists(dir, "a/x"));
    CHECK(scratch_exists(dir, "b/y"));
    CHECK_INT(dxl_trash_or_delete(paths, 2, NULL, 1, why, sizeof why, &e), 0);
    CHECK(!scratch_exists(dir, "a"));
    CHECK(!scratch_exists(dir, "b"));
    CHECK_INT(g_asked, 0);
    unset_dword(POLICIES, L"NoRecycleFiles", made);
    CHECK_INT(dxl_trash_can(dir, NULL), 1);

    /* The drive's own setting, under its volume's key: where Wine names
     * the volume. */
    wchar_t *w = dxl_w(dir, 1), root[MAX_PATH], volume[MAX_PATH], key[MAX_PATH] =
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\BitBucket\\Volume\\";
    wchar_t *open = NULL;
    if (GetVolumePathNameW(w, root, MAX_PATH) && GetVolumeNameForVolumeMountPointW(root, volume, MAX_PATH))
        open = wcschr(volume, L'{');
    if (open && wcschr(open, L'}')) {
        wcschr(open, L'}')[1] = L'\0';
        wcscat(key, open);
        scratch_write(dir, "c/z", "c");
        char *c = scratch_path(dir, "c");
        made = set_dword(key, L"NukeOnDelete", 1);
        CHECK(made >= 0);
        CHECK_INT(dxl_trash(c, NULL, NULL, 0, &e), -1);
        CHECK(strstr(dxl_err_msg(&e), "the Recycle Bin is off for its drive") != NULL);
        CHECK(scratch_exists(dir, "c/z"));
        unset_dword(key, L"NukeOnDelete", made);
        CHECK_INT(dxl_trash_can(c, NULL), 1);
        /* One bigger than the drive's Recycle Bin, by its MaxCapacity in
         * MB: the shell's "unknown error" for several at once. */
        DWORD was = 0, size = sizeof was;
        int had = RegGetValueW(HKEY_CURRENT_USER, key, L"MaxCapacity", RRF_RT_REG_DWORD, NULL, &was, &size) ==
                  ERROR_SUCCESS;
        size_t big = 2 * 1024 * 1024;
        char *bytes = dxl_xmalloc(big + 1);
        memset(bytes, 'x', big);
        bytes[big] = '\0';
        scratch_write(dir, "c/big", bytes);
        free(bytes);
        made = set_dword(key, L"MaxCapacity", 1);
        CHECK_INT(dxl_trash(c, NULL, NULL, 0, &e), -1);
        CHECK(strstr(dxl_err_msg(&e), "it is bigger than its drive's Recycle Bin") != NULL);
        CHECK(scratch_exists(dir, "c/big"));
        if (had) set_dword(key, L"MaxCapacity", was);
        else unset_dword(key, L"MaxCapacity", made);
        CHECK_INT(dxl_trash_can(c, NULL), 1);
        free(c);
    } else {
        printf("  no volume name for its drive: the drive's own setting not tried\n");
    }
    dxl_trash_test_op = NULL;
    CHECK_INT(g_asked, 0);
    free(w);
    free(a);
    free(b);
    scratch_remove(dir);
    free(dir);
}

TEST_MAIN_BEGIN
    RUN(test_trash);
    RUN(test_trash_all);
    RUN(test_trash_part);
    RUN(test_trash_off);
TEST_MAIN_END
