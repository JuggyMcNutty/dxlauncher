#define _FILE_OFFSET_BITS 64
#define _GNU_SOURCE
#include "core/installer.h"
#include "core/decode.h"
#include "core/install.h"
#include "core/paths.h"
#include "platform/fs.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define ARG_LEN 1024
#define STAGE   ".dxl-unpacking"

struct dxl_unpack_target {
    size_t   data;   /* the data entry */
    size_t   file;   /* the file of paths it goes into */
    uint64_t at;     /* where in it */
    uint64_t size;   /* its bytes there */
    int      part;   /* a GOG file part: a zlib stream, unpacked */
};

/* ---- names ------------------------------------------------------------- */

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c; }

static int same_ci(const char *a, const char *b) {
    while (*a && lower((unsigned char)*a) == lower((unsigned char)*b)) a++, b++;
    return lower((unsigned char)*a) == lower((unsigned char)*b);
}

static int starts_ci(const char *s, const char *prefix) {
    while (*prefix && lower((unsigned char)*s) == lower((unsigned char)*prefix)) s++, prefix++;
    return !*prefix;
}

static int by_path(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

int dxl_installer_list(const char *dir, char **out, int max) {
    DIR *d = dir ? opendir(dir) : NULL;
    if (!d) return 0;
    int n = 0;
    struct dirent *e;
    while (n < max && (e = readdir(d))) {
        size_t len = strlen(e->d_name);
        if (len < 17 || !starts_ci(e->d_name, "setup_deus_ex") || !same_ci(e->d_name + len - 4, ".exe")) continue;
        char *path = dxl_path_join(dir, e->d_name);
        if (dxl_path_exists(path) && !dxl_path_is_dir(path)) out[n++] = path;
        else free(path);
    }
    closedir(d);
    qsort(out, (size_t)n, sizeof *out, by_path);
    return n;
}

/* Where an installer's path goes in the game's folder, "System/Core.u":
 * {app}'s files (need_app), or a path GOG's parts name, relative to it. NULL
 * for any other ({tmp}, {sys}...), for GOG's redistributables (__redist),
 * and with *bad set for one that would leave the folder (.., a drive). */
static char *game_path(const char *dest, int need_app, int *bad) {
    const char *p = dest;
    if (starts_ci(p, "{app}")) p += 5;
    else if (need_app) return NULL;
    if (strchr(p, '{')) return NULL;
    char *out = dxl_xmalloc(strlen(p) + 1);
    size_t o = 0;
    for (const char *seg = p;;) {
        size_t n = strcspn(seg, "\\/");
        if ((n == 2 && seg[0] == '.' && seg[1] == '.') || memchr(seg, ':', n)) {
            *bad = 1;
            free(out);
            return NULL;
        }
        if (n && !(n == 1 && seg[0] == '.')) {
            if (o) out[o++] = '/';
            memcpy(out + o, seg, n);
            o += n;
        }
        if (!seg[n]) break;
        seg += n + 1;
    }
    out[o] = '\0';
    if (!o || (starts_ci(out, "__redist") && (out[8] == '/' || !out[8]))) {
        free(out);
        return NULL;
    }
    return out;
}

/* GOG's Pascal call in BeforeInstall or AfterInstall, name('a', 'b', 3) or
 * its _dependency: its first 3 arguments into args; how many it has, or -1
 * when code is no call of the name's. */
static int call_of(const char *code, const char *name, char args[3][ARG_LEN]) {
    const char *p = code;
    while (*p == ' ' || *p == '\t') p++;
    size_t k = strlen(name);
    if (strncmp(p, name, k) != 0) return -1;
    p += k;
    if (!strncmp(p, "_dependency", 11)) p += 11;
    while (*p == ' ' || *p == '\t') p++;
    if (*p++ != '(') return -1;
    for (int got = 0;; got++) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == ')' && got == 0) return 0;
        char *out = got < 3 ? args[got] : NULL;
        size_t o = 0;
        if (*p == '\'') {
            for (p++;; p++) {
                if (!*p) return -1;
                if (*p == '\'' && p[1] != '\'') break;
                if (*p == '\'') p++;   /* '' is a quote */
                if (out && o + 1 < ARG_LEN) out[o++] = *p;
            }
            p++;
        } else {
            for (; *p && *p != ',' && *p != ')' && *p != ' ' && *p != '\t'; p++)
                if (out && o + 1 < ARG_LEN) out[o++] = *p;
        }
        if (out) out[o] = '\0';
        while (*p == ' ' || *p == '\t') p++;
        if (*p == ')') return got + 1;
        if (*p++ != ',') return -1;
    }
}

/* ---- what is unpacked ------------------------------------------------------ */

/* path, the installer's next file of the game's: the earlier of its path
 * dropped. Its place in paths. */
static size_t add_file(dxl_installer *in, char *path) {
    for (size_t i = 0; i < in->count; i++)
        if (in->paths[i] && same_ci(in->paths[i], path)) {
            free(in->paths[i]);
            in->paths[i] = NULL;
            in->files--;
            in->bytes -= in->sizes[i];
        }
    in->paths[in->count] = path;
    in->sizes[in->count] = 0;
    in->files++;
    return in->count++;
}

static void add_target(dxl_installer *in, size_t data, size_t file, uint64_t size, int part) {
    if (!in->paths[file]) return;
    dxl_unpack_target *t = &in->targets[in->target_count++];
    t->data = data;
    t->file = file;
    t->at = in->sizes[file];
    t->size = size;
    t->part = part;
    in->sizes[file] += size;
    in->bytes += size;
}

void dxl_installer_free(dxl_installer *in) {
    for (size_t i = 0; i < in->count; i++) free(in->paths[i]);
    free(in->paths);
    free(in->sizes);
    free(in->targets);
    dxl_inno_free(&in->inno);
    memset(in, 0, sizeof *in);
}

int dxl_installer_open(const char *path, dxl_installer *out, dxl_err *err) {
    memset(out, 0, sizeof *out);
    if (dxl_inno_open(path, &out->inno, err) != 0) return -1;
    const dxl_inno *in = &out->inno;
    size_t cap = in->file_count ? in->file_count : 1;
    out->paths = dxl_xmalloc(cap * sizeof *out->paths);
    out->sizes = dxl_xmalloc(cap * sizeof *out->sizes);
    out->targets = dxl_xmalloc(cap * sizeof *out->targets);
    size_t cur = SIZE_MAX;     /* the file GOG's parts go into; SIZE_MAX, none of the game's */
    unsigned long parts = 0;   /* its parts still to come */
    char a[3][ARG_LEN], b[3][ARG_LEN];
    for (size_t i = 0; i < in->file_count; i++) {
        const dxl_inno_file *f = &in->files[i];
        if (f->data == DXL_INNO_NONE || !f->user_file) continue;
        int na = in->gog ? call_of(f->before_install, "before_install", a) : -1;
        int nb = in->gog ? call_of(f->after_install, "after_install", b) : -1;
        const char *dest = f->dest;
        int need_app = 1, bad = 0;
        if (na >= 1) {   /* a file GOG ships in parts begins: its path, its parts */
            if (na >= 2 && a[1][0]) {
                dest = a[1];
                need_app = 0;
            }
            parts = na >= 3 ? strtoul(a[2], NULL, 10) : 1;
            if (!parts) parts = 1;
            cur = SIZE_MAX;
            char *p = nb >= 3 ? game_path(dest, need_app, &bad) : NULL;
            if (p) cur = add_file(out, p);
        }
        if (!bad && nb >= 3 && parts > 0) {   /* one of its parts */
            parts--;
            if (cur != SIZE_MAX) add_target(out, f->data, cur, strtoull(b[2], NULL, 10), 1);
            continue;
        }
        parts = 0;
        cur = SIZE_MAX;
        char *p = bad ? NULL : game_path(dest, need_app, &bad);
        if (bad) {
            dxl_err_set(err, "a file of it would go outside the game's folder: %s", dest);
            dxl_installer_free(out);
            return -1;
        }
        if (p) add_target(out, f->data, add_file(out, p), in->data[f->data].size, 0);
    }
    for (size_t i = 0; i < out->count; i++)
        if (out->paths[i] && same_ci(out->paths[i], "System/DeusEx.exe")) return 0;
    dxl_err_set(err, "it is not Deus Ex's: there is no System\\DeusEx.exe in it");
    dxl_installer_free(out);
    return -1;
}

/* ---- the unpack ------------------------------------------------------------ */

typedef struct {
    const dxl_installer *in;
    const char          *stage;     /* <dest>/.dxl-unpacking */
    size_t              *first;     /* each data entry's targets: order[first[d]] to order[first[d + 1] - 1] */
    size_t              *order;
    FILE               **out;       /* each target's file, while its entry is read */
    dxl_decoder        **zlib;      /* each part's */
    int                 *ended;     /* each part's stream ended */
    uint64_t            *done;      /* each target's bytes written */
    unsigned char       *made;      /* each file: begun */
    size_t              *pending;   /* each file: its targets not written yet */
    int                  files_done;
    long long            bytes_done;
    dxl_unpack_progress  progress;
    void                *ctx;
    dxl_err             *err;
    int                  failed;
    uint8_t              buf[65536];
} unpacking;

static int failed(unpacking *u) {
    u->failed = 1;
    return 1;
}

static int open_target(unpacking *u, size_t ti) {
    const dxl_unpack_target *t = &u->in->targets[ti];
    const char *path = u->in->paths[t->file];
    char *full = dxl_path_join(u->stage, path);
    char *dir = dxl_path_dirname(full);
    int ok = dxl_path_mkdirs(dir) == 0;
    FILE *f = ok ? fopen(full, u->made[t->file] ? "r+b" : "wb") : NULL;
    if (f && fseeko(f, (off_t)t->at, SEEK_SET) != 0) {
        fclose(f);
        f = NULL;
    }
    if (!f) dxl_err_set(u->err, "%s could not be written: %s", path, strerror(errno));
    free(dir);
    free(full);
    if (!f) return -1;
    u->made[t->file] = 1;
    u->out[ti] = f;
    if (t->part) u->zlib[ti] = dxl_decoder_new(DXL_DECODE_ZLIB);
    return 0;
}

static int put(unpacking *u, size_t ti, const uint8_t *bytes, size_t n) {
    const dxl_unpack_target *t = &u->in->targets[ti];
    if (u->done[ti] + n > t->size) {
        dxl_err_set(u->err, "it is damaged: %s is longer than the installer says", u->in->paths[t->file]);
        return -1;
    }
    if (n && fwrite(bytes, 1, n, u->out[ti]) != n) {
        dxl_err_set(u->err, "%s could not be written: %s", u->in->paths[t->file], strerror(errno));
        return -1;
    }
    u->done[ti] += n;
    u->bytes_done += (long long)n;
    return 0;
}

/* A part's bytes through its zlib stream; n 0, what it holds still. */
static int put_part(unpacking *u, size_t ti, const uint8_t *bytes, size_t n) {
    const dxl_unpack_target *t = &u->in->targets[ti];
    for (;;) {
        size_t made;
        int r = dxl_decoder_run(u->zlib[ti], &bytes, &n, u->buf, sizeof u->buf, &made, u->err);
        if (r < 0) {
            char why[sizeof u->err->msg];
            snprintf(why, sizeof why, "%s", dxl_err_msg(u->err));
            dxl_err_set(u->err, "it is damaged: a part of %s: %s", u->in->paths[t->file], why);
            return -1;
        }
        if (put(u, ti, u->buf, made) != 0) return -1;
        if (r == 1) {
            u->ended[ti] = 1;
            if (n) {
                dxl_err_set(u->err, "it is damaged: a part of %s runs on past its end", u->in->paths[t->file]);
                return -1;
            }
            return 0;
        }
        if (!made && !n) return 0;
    }
}

static int finish(unpacking *u, size_t ti) {
    const dxl_unpack_target *t = &u->in->targets[ti];
    int ok = !t->part || put_part(u, ti, NULL, 0) == 0;
    if (ok && ((t->part && !u->ended[ti]) || u->done[ti] != t->size)) {
        dxl_err_set(u->err, "it is damaged: %s is shorter than the installer says", u->in->paths[t->file]);
        ok = 0;
    }
    if (fclose(u->out[ti]) != 0 && ok) {
        dxl_err_set(u->err, "%s could not be written: %s", u->in->paths[t->file], strerror(errno));
        ok = 0;
    }
    u->out[ti] = NULL;
    dxl_decoder_free(u->zlib[ti]);
    u->zlib[ti] = NULL;
    if (!ok) return -1;
    if (!--u->pending[t->file]) u->files_done++;
    return 0;
}

static int piece(void *ctx, size_t entry, const uint8_t *bytes, size_t n) {
    unpacking *u = ctx;
    for (size_t k = u->first[entry]; k < u->first[entry + 1]; k++) {
        size_t ti = u->order[k];
        if (!u->in->paths[u->in->targets[ti].file]) continue;
        if (!u->out[ti] && open_target(u, ti) != 0) return failed(u);
        int r = !bytes                        ? finish(u, ti)
                : u->in->targets[ti].part     ? put_part(u, ti, bytes, n)
                                              : put(u, ti, bytes, n);
        if (r != 0) return failed(u);
    }
    if (u->progress && u->progress(u->ctx, u->files_done, (int)u->in->files, u->bytes_done, (long long)u->in->bytes))
        return 1;
    return 0;
}

/* The game's folders and files at its top, each once: "System", "Maps". */
static int top_names(const dxl_installer *in, char ***out) {
    int n = 0;
    *out = dxl_xmalloc((in->count ? in->count : 1) * sizeof **out);
    for (size_t i = 0; i < in->count; i++) {
        if (!in->paths[i]) continue;
        size_t k = strcspn(in->paths[i], "/");
        char *top = dxl_xmalloc(k + 1);
        memcpy(top, in->paths[i], k);
        top[k] = '\0';
        int seen = 0;
        for (int j = 0; j < n && !seen; j++) seen = same_ci((*out)[j], top);
        if (seen) free(top);
        else (*out)[n++] = top;
    }
    return n;
}

/* stage's folders and files moved up into dest; -1 with why, those moved
 * put back. Its names are read and the folder closed before the first
 * move: POSIX leaves it unsaid whether readdir lists an entry renamed out of
 * its folder since the folder was opened. */
static int move_up(const char *stage, const char *dest, dxl_err *err) {
    DIR *d = opendir(stage);
    if (!d) {
        dxl_err_set(err, "%s could not be read: %s", stage, strerror(errno));
        return -1;
    }
    char **names = NULL;
    size_t count = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        names = dxl_xrealloc(names, (count + 1) * sizeof *names);
        names[count++] = dxl_xstrdup(e->d_name);
    }
    closedir(d);
    size_t n = 0;   /* names[0..n) moved */
    int rc = 0;
    for (; n < count; n++) {
        char *from = dxl_path_join(stage, names[n]), *to = dxl_path_join(dest, names[n]);
        if (dxl_fs_replace(from, to) != 0) {
            dxl_err_set(err, "%s could not be moved into %s: %s", names[n], dest, strerror(errno));
            rc = -1;
        }
        free(from);
        free(to);
        if (rc != 0) break;
    }
    for (size_t i = 0; i < count; i++) {
        if (rc != 0 && i < n) {
            char *from = dxl_path_join(dest, names[i]), *to = dxl_path_join(stage, names[i]);
            if (dxl_fs_replace(from, to) != 0) dxl_fs_remove_tree(from);
            free(from);
            free(to);
        }
        free(names[i]);
    }
    free(names);
    return rc;
}

/* Whether dest can take the game: no game in it, nor a folder or file of
 * the game's names. */
int dxl_installer_fits(const dxl_installer *in, const char *dest, unsigned long long room, dxl_err *err) {
    if (room >= in->bytes) return 0;
    dxl_err_set(err, "there is not room for it in %s: %llu MB are free there, and the game's files are %llu MB", dest,
                room / 1000000, (unsigned long long)(in->bytes + 999999) / 1000000);
    return -1;
}

char *dxl_installer_dest_in(const char *dir) {
    DIR *d = opendir(dir);
    int empty = d != NULL;
    for (struct dirent *e; empty && (e = readdir(d));)
        if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) empty = 0;
    if (d) closedir(d);
    return empty ? dxl_xstrdup(dir) : dxl_path_join(dir, "Deus Ex");
}

/* dest, or the nearest folder above it that is there: the one whose volume
 * dest is made on (caller frees). */
static char *nearest_folder(const char *dest) {
    char *p = dxl_xstrdup(dest);
    while (!dxl_path_is_dir(p)) {
        char *up = dxl_path_dirname(p);
        if (!strcmp(up, p)) {
            free(up);
            break;
        }
        free(p);
        p = up;
    }
    return p;
}

static int room_for(const dxl_installer *in, const char *dest, dxl_err *err) {
    dxl_install have;
    dxl_install_check(dest, &have);
    int found = have.found;
    dxl_install_free(&have);
    if (found) {
        dxl_err_set(err, "%s holds a game already", dest);
        return -1;
    }
    char **tops;
    int n = top_names(in, &tops), rc = 0;
    for (int i = 0; i < n; i++) {
        char *there = rc == 0 ? dxl_path_resolve_ci(dest, tops[i]) : NULL;
        if (there) {
            dxl_err_set(err, "%s has a %s of its own already: the game's would take its place", dest, tops[i]);
            rc = -1;
        }
        free(there);
        free(tops[i]);
    }
    free(tops);
    return rc;
}

int dxl_installer_unpack(const dxl_installer *in, const char *dest, dxl_unpack_progress progress, void *ctx,
                         dxl_err *err) {
    int made_dest = !dxl_path_exists(dest);
    if (!made_dest && !dxl_path_is_dir(dest)) {
        dxl_err_set(err, "%s is a file, not a folder", dest);
        return -1;
    }
    if (room_for(in, dest, err) != 0) return -1;
    unsigned long long room;
    char *on = nearest_folder(dest);
    int told = dxl_fs_free_space(on, &room) == 0;
    free(on);
    if (told && dxl_installer_fits(in, dest, room, err) != 0) return -1;
    char *stage = dxl_path_join(dest, STAGE);
    dxl_fs_remove_tree(stage);   /* an unpack's cut short before */
    if (dxl_path_mkdirs(stage) != 0) {
        dxl_err_set(err, "%s could not be made: %s", stage, strerror(errno));
        free(stage);
        return -1;
    }
    size_t nd = in->inno.data_count, nt = in->target_count;
    unpacking *u = dxl_xmalloc(sizeof *u);
    memset(u, 0, sizeof *u);
    u->in = in;
    u->stage = stage;
    u->progress = progress;
    u->ctx = ctx;
    u->err = err;
    u->first = dxl_xmalloc((nd + 1) * sizeof *u->first);
    u->order = dxl_xmalloc((nt ? nt : 1) * sizeof *u->order);
    u->out = dxl_xmalloc((nt ? nt : 1) * sizeof *u->out);
    u->zlib = dxl_xmalloc((nt ? nt : 1) * sizeof *u->zlib);
    u->ended = dxl_xmalloc((nt ? nt : 1) * sizeof *u->ended);
    u->done = dxl_xmalloc((nt ? nt : 1) * sizeof *u->done);
    u->made = dxl_xmalloc(in->count ? in->count : 1);
    u->pending = dxl_xmalloc((in->count ? in->count : 1) * sizeof *u->pending);
    uint8_t *wanted = dxl_xmalloc(nd ? nd : 1);
    memset(u->first, 0, (nd + 1) * sizeof *u->first);
    memset(u->out, 0, (nt ? nt : 1) * sizeof *u->out);
    memset(u->zlib, 0, (nt ? nt : 1) * sizeof *u->zlib);
    memset(u->ended, 0, (nt ? nt : 1) * sizeof *u->ended);
    memset(u->done, 0, (nt ? nt : 1) * sizeof *u->done);
    memset(u->made, 0, in->count ? in->count : 1);
    memset(wanted, 0, nd ? nd : 1);
    memset(u->pending, 0, (in->count ? in->count : 1) * sizeof *u->pending);
    /* Each data entry's targets, in the order they were found. */
    for (size_t t = 0; t < nt; t++) u->first[in->targets[t].data + 1]++;
    for (size_t d = 0; d < nd; d++) u->first[d + 1] += u->first[d];
    size_t *fill = dxl_xmalloc((nd ? nd : 1) * sizeof *fill);
    for (size_t d = 0; d < nd; d++) fill[d] = u->first[d];
    for (size_t t = 0; t < nt; t++) {
        u->order[fill[in->targets[t].data]++] = t;
        if (!in->paths[in->targets[t].file]) continue;
        wanted[in->targets[t].data] = 1;
        u->pending[in->targets[t].file]++;
    }
    free(fill);
    int rc = progress && progress(ctx, 0, (int)in->files, 0, (long long)in->bytes) ? 1 : 0;
    if (rc == 0) rc = dxl_inno_read(&in->inno, wanted, piece, u, err);
    if (rc == 1 && u->failed) rc = -1;
    for (size_t t = 0; t < nt; t++) {   /* stopped or failed in a file */
        if (u->out[t]) fclose(u->out[t]);
        dxl_decoder_free(u->zlib[t]);
    }
    if (rc == 0) {
        dxl_install got;
        dxl_install_check(stage, &got);
        if (!got.ok) {
            dxl_err_set(err, "what it unpacks is not a game DXLauncher plays: %s", got.problem);
            rc = -1;
        }
        dxl_install_free(&got);
    }
    if (rc == 0 && move_up(stage, dest, err) != 0) rc = -1;
    dxl_fs_remove_tree(stage);
    if (rc != 0 && made_dest) dxl_fs_remove_tree(dest);
    free(wanted);
    free(u->first);
    free(u->order);
    free(u->out);
    free(u->zlib);
    free(u->ended);
    free(u->done);
    free(u->made);
    free(u->pending);
    free(u);
    free(stage);
    return rc;
}
