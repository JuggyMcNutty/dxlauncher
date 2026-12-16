/* Windows' Recycle Bin, where what the launcher deletes of the player's
 * goes (platform/trash.h), to be restored from it, never removed outright:
 * the shell's delete with undo (SHFileOperationW, FOF_ALLOWUNDO). A drive
 * with no Recycle Bin of its own -- a network share, some removable ones --
 * takes nothing, nor does one whose Recycle Bin is off, by its own setting
 * (the Recycle Bin's properties, "Don't move files to the Recycle Bin") or
 * by the policy that turns it off for every drive: there the shell's
 * delete with undo deletes for good, asking nothing whatever its flags, so
 * the launcher finds such a drive first and asks itself, as it does of a
 * folder bigger than its drive's Recycle Bin (bugs.md LPORT.32). The
 * Recycle Bin says nothing back about where it put a
 * thing, so the launcher cannot take one back itself: all of several, or
 * none, is each first moved aside and back, which fails for one in use
 * with nothing gone, then all of them recycled together, each by its own
 * name, which the Recycle Bin restores it to.
 */
#include "platform/trash.h"
#include "platform/win32/internal.h"
#include "core/log.h"
#include "core/paths.h"
#include "platform/fs.h"

#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define POLICIES L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer"
#define VOLUMES  L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\BitBucket\\Volume\\"

/* The DWORD value under hive's key into v: 1 there, 0 not. */
static int dword_get(HKEY hive, const wchar_t *key, const wchar_t *value, DWORD *v) {
    DWORD size = sizeof *v;
    return RegGetValueW(hive, key, value, RRF_RT_REG_DWORD, NULL, v, &size) == ERROR_SUCCESS;
}

static int dword_on(HKEY hive, const wchar_t *key, const wchar_t *value) {
    DWORD v = 0;
    return dword_get(hive, key, value, &v) && v != 0;
}

/* The key of the Recycle Bin's settings for the volume whose root is root,
 * which its properties write: VOLUMES and the {...} of \\?\Volume{...}\.
 * 0 where the volume has no such name. */
static int volume_key(const wchar_t *root, wchar_t key[MAX_PATH]) {
    wchar_t volume[MAX_PATH];
    if (!GetVolumeNameForVolumeMountPointW(root, volume, MAX_PATH)) return 0;
    wchar_t *open = wcschr(volume, L'{'), *close = open ? wcschr(open, L'}') : NULL;
    if (!close || wcslen(VOLUMES) + (size_t)(close - open) + 2 >= MAX_PATH) return 0;
    close[1] = L'\0';
    wcscpy(key, VOLUMES);
    wcscat(key, open);
    return 1;
}

/* Why the drive whose root is root takes nothing into a Recycle Bin, or
 * NULL where it does: none there, the policy "Do not move deleted files to
 * the Recycle Bin" (NoRecycleFiles, the user's or the machine's), or the
 * drive's own setting (NukeOnDelete). */
static const char *no_bin(const wchar_t *root) {
    UINT type = GetDriveTypeW(root);
    if (type == DRIVE_REMOTE || type == DRIVE_CDROM || type == DRIVE_RAMDISK) return "its drive has no Recycle Bin";
    SHQUERYRBINFO info;
    memset(&info, 0, sizeof info);
    info.cbSize = sizeof info;
    if (SHQueryRecycleBinW(root, &info) != S_OK) return "its drive has no Recycle Bin";
    if (dword_on(HKEY_CURRENT_USER, POLICIES, L"NoRecycleFiles") ||
        dword_on(HKEY_LOCAL_MACHINE, POLICIES, L"NoRecycleFiles"))
        return "a policy keeps the Recycle Bin off for every drive";
    wchar_t key[MAX_PATH];
    if (volume_key(root, key) && dword_on(HKEY_CURRENT_USER, key, L"NukeOnDelete"))
        return "the Recycle Bin is off for its drive";
    return NULL;
}

/* path's size in bytes, its folders' files counted whole, a link not
 * followed. */
static uint64_t tree_size(const wchar_t *path) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &a)) return 0;
    if (!(a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (a.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
        return ((uint64_t)a.nFileSizeHigh << 32) | a.nFileSizeLow;
    size_t n = wcslen(path);
    wchar_t *pattern = dxl_xmalloc((n + 3) * sizeof *pattern);
    wcscpy(pattern, path);
    wcscpy(pattern + n, L"\\*");
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileExW(pattern, FindExInfoBasic, &f, FindExSearchNameMatch, NULL, 0);
    free(pattern);
    if (h == INVALID_HANDLE_VALUE) return 0;
    uint64_t total = 0;
    do {
        if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..")) continue;
        if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
            wchar_t *sub = dxl_xmalloc((n + wcslen(f.cFileName) + 2) * sizeof *sub);
            wcscpy(sub, path);
            wcscat(sub, L"\\");
            wcscat(sub, f.cFileName);
            total += tree_size(sub);
            free(sub);
        } else {
            total += ((uint64_t)f.nFileSizeHigh << 32) | f.nFileSizeLow;
        }
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return total;
}

/* Why path cannot go to the Recycle Bin, or NULL where it can: its drive
 * has none or has it off, or it is bigger than the drive's Recycle Bin
 * (MaxCapacity, in MB, where its properties set one), which the shell
 * meets with an "unknown error" of its own for several at once. */
static const char *why_not(const char *path) {
    if (!dxl_path_exists(path)) return "it is not there";
    char *real = dxl_fs_real(path);
    if (!real) return "it is not there";
    wchar_t *w = dxl_w(real, 1);
    free(real);
    /* The drive's root, "C:\", or the share's. */
    wchar_t root[MAX_PATH], key[MAX_PATH];
    const char *because = GetVolumePathNameW(w, root, MAX_PATH) ? no_bin(root) : "its drive is not found";
    DWORD mb = 0;
    if (!because && volume_key(root, key) && dword_get(HKEY_CURRENT_USER, key, L"MaxCapacity", &mb) &&
        tree_size(w) > (uint64_t)mb * 1024 * 1024)
        because = "it is bigger than its drive's Recycle Bin";
    free(w);
    return because;
}

int dxl_trash_can(const char *path, const char *data_home) {
    (void)data_home;
    return why_not(path) == NULL;
}

int (*dxl_trash_test_op)(struct _SHFILEOPSTRUCTW *op);

/* The window the shell's question stands in front of: this thread's first
 * top-level window shown, the launcher's; NULL for none. */
static BOOL CALLBACK first_shown(HWND w, LPARAM out) {
    if (!IsWindowVisible(w) || GetWindow(w, GW_OWNER)) return TRUE;
    *(HWND *)out = w;
    return FALSE;
}

static HWND owner(void) {
    HWND w = NULL;
    EnumThreadWindows(GetCurrentThreadId(), first_shown, (LPARAM)&w);
    return w;
}

/* paths, n of them, into the Recycle Bin in one go. The shell takes them
 * one by one and stops at the first that fails, those before it gone, or
 * passes over one its question was answered No for: each looked for after
 * a failure, and what went said (bugs.md LPORT.14). SHFileOperationW's
 * answer is its own code, no GetLastError's: said as a number. */
static int recycle(wchar_t *const *paths, int n, dxl_err *err) {
    size_t len = 2;
    for (int i = 0; i < n; i++) len += wcslen(paths[i]) + 1;
    wchar_t *from = dxl_xmalloc(len * sizeof *from), *p = from;
    for (int i = 0; i < n; i++) {
        wcscpy(p, paths[i]);
        p += wcslen(paths[i]) + 1;
    }
    *p = 0;   /* the list ends with two NULs */
    SHFILEOPSTRUCTW op;
    memset(&op, 0, sizeof op);
    /* Its question in front of the launcher's window, whose frames stop
     * until it is answered. */
    op.hwnd = owner();
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    /* FOF_WANTNUKEWARNING: Windows' word before what it would delete for
     * good, where it gives one. It gives none for a drive whose Recycle
     * Bin is off, nor a question but an "unknown error" for several at once
     * of which one is too big for it: what the launcher finds first
     * (why_not), the error's Cancel deleting nothing (bugs.md LPORT.32). */
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_WANTNUKEWARNING | FOF_NOERRORUI | FOF_SILENT;
    int rc = dxl_trash_test_op ? dxl_trash_test_op(&op) : SHFileOperationW(&op);
    free(from);
    if (rc == 0 && !op.fAnyOperationsAborted) return 0;
    int gone = 0, left = -1;
    for (int i = 0; i < n; i++) {
        DWORD e = GetFileAttributesW(paths[i]) == INVALID_FILE_ATTRIBUTES ? GetLastError() : 0;
        if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) {
            char *u = dxl_u8(paths[i], 1);
            dxl_log("the Recycle Bin took %s", u);
            free(u);
            gone++;
        } else if (left < 0) {
            left = i;
        }
    }
    /* Each gone, the failure past the last: what was asked is done. */
    if (left < 0) return 0;
    if (!gone) {
        dxl_err_set(err, "the Recycle Bin took nothing (error 0x%X)", (unsigned)rc);
    } else {
        char *u = dxl_u8(paths[left], 1);
        if (n - gone > 1)
            dxl_err_set(err, "the Recycle Bin took %d of %d and stopped (error 0x%X): %s and %d more stay", gone, n,
                        (unsigned)rc, u, n - gone - 1);
        else
            dxl_err_set(err, "the Recycle Bin took %d of %d and stopped (error 0x%X): %s stays", gone, n,
                        (unsigned)rc, u);
        free(u);
    }
    return -1;
}

int dxl_trash(const char *path, const char *data_home, char *name, size_t name_size, dxl_err *err) {
    (void)data_home;
    const char *because = why_not(path);
    if (because) {
        dxl_err_set(err, "%s cannot go to the Recycle Bin: %s", path, because);
        return -1;
    }
    if (name && name_size) name[0] = '\0';
    wchar_t *w = dxl_w(path, 1);
    int rc = recycle(&w, 1, err);
    free(w);
    return rc;
}

int dxl_trash_undo(const char *data_home, const char *name, const char *path, dxl_err *err) {
    (void)data_home; (void)name;
    dxl_err_set(err, "%s is in the Recycle Bin: restore it from there", path);
    return -1;
}

/* The n paths, each there and each a Recycle Bin takes, into it: each
 * moved aside first -- in use, it cannot be, and nothing has gone -- then
 * each back by its name, then all of them recycled together. */
static int recycle_all(char *const paths[], int n, dxl_err *err) {
    size_t m = (size_t)(n > 0 ? n : 1);
    char **staged = dxl_xmalloc(m * sizeof *staged);
    wchar_t **wide = dxl_xmalloc(m * sizeof *wide);
    memset(staged, 0, m * sizeof *staged);
    int count = 0, rc = 0;
    for (int i = 0; i < n && rc == 0; i++) {
        size_t len = strlen(paths[i]) + 32;
        staged[i] = dxl_xmalloc(len);
        snprintf(staged[i], len, "%s.deleting-%lu", paths[i], (unsigned long)GetCurrentProcessId());
        if (dxl_fs_replace(paths[i], staged[i]) != 0) {
            dxl_err_set(err, "%s is in use: nothing was deleted", paths[i]);
            free(staged[i]);
            staged[i] = NULL;
            rc = -1;
            break;
        }
        wide[count++] = dxl_w(paths[i], 1);
    }
    for (int i = 0; i < n; i++)
        if (staged[i] && dxl_fs_replace(staged[i], paths[i]) != 0) {
            dxl_log("warning: %s stays as %s", paths[i], staged[i]);
            if (rc == 0) dxl_err_set(err, "%s could not be put back: nothing was deleted", paths[i]);
            rc = -1;
        }
    if (rc == 0 && count) rc = recycle(wide, count, err);
    for (int i = 0; i < count; i++) free(wide[i]);
    for (int i = 0; i < n; i++) free(staged[i]);
    free(wide);
    free(staged);
    return rc;
}

/* platform/trash.h's, with Windows' Recycle Bin: what no Recycle Bin takes
 * -- its drive has none, or has it off -- found before anything goes;
 * without for_good nothing goes, and with it the rest to the Recycle Bin,
 * all of them or none, then those for good (bugs.md LPORT.32). */
int dxl_trash_or_delete(char *const paths[], int n, const char *data_home, int for_good, char *why,
                        size_t why_size, dxl_err *err) {
    (void)data_home;
    if (why && why_size) why[0] = '\0';
    size_t m = (size_t)(n > 0 ? n : 1);
    char **takes = dxl_xmalloc(m * sizeof *takes), **none = dxl_xmalloc(m * sizeof *none);
    int nt = 0, nn = 0, rc = 0;
    size_t told = 0;
    for (int i = 0; i < n; i++) {
        if (!dxl_path_exists(paths[i])) continue;
        const char *because = why_not(paths[i]);
        if (!because) {
            takes[nt++] = paths[i];
            continue;
        }
        none[nn++] = paths[i];
        if (why && told < why_size)
            told += (size_t)snprintf(why + told, why_size - told, "%s%s: %s", told ? "\n" : "", paths[i], because);
        if (!for_good) dxl_err_set(err, "%s cannot go to the Recycle Bin: %s", paths[i], because);
    }
    if (nn && !for_good) rc = DXL_TRASH_NONE;
    else if (nt) rc = recycle_all(takes, nt, err);
    /* Last, what no Recycle Bin takes, for good: what cannot be put back
     * goes once the rest is in it. */
    for (int i = 0; i < nn && rc == 0; i++) {
        if (dxl_fs_remove_tree(none[i]) != 0) {
            dxl_log("warning: %s is left (error %lu)", none[i], (unsigned long)GetLastError());
            dxl_err_set(err, "%s could not be deleted whole", none[i]);
            rc = 1;
        } else {
            dxl_log("%s: deleted for good, no Recycle Bin taking it", none[i]);
        }
    }
    free(takes);
    free(none);
    return rc;
}

int dxl_trash_all(char *const paths[], int n, const char *data_home, dxl_err *err) {
    int rc = dxl_trash_or_delete(paths, n, data_home, 0, NULL, 0, err);
    return rc == DXL_TRASH_NONE ? -1 : rc;
}
