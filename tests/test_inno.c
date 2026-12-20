/* core/inno.h: installers tests/inno_writer.h writes in each layout read --
 * 5.5.7's and 5.6.0's, which one version text names, 5.6.2's (GOG's), 6.0's,
 * 6.1's, 6.3's -- each stored and LZMA2's, read whole, every file's SHA-1
 * the installer's; the writer's own streams decoded as the reader decodes
 * them; the x86 call filter undone alike in pieces of any size; what is no
 * installer refused. With --corpus, Inno Setup's own installers
 * (cmake/deps.lock pins them; DXL_INNO_CORPUS, the folder they are fetched
 * to): each read whole but 6.4's, refused; a skip (77) where none is. */
#include "test.h"
#include "core/decode.h"
#include "core/inno.h"
#include "core/paths.h"
#include "inno_writer.h"

#include <dirent.h>

#ifndef DXL_INNO_CORPUS
#define DXL_INNO_CORPUS "deps/cache/src"
#endif

static char dir[512];

static void scratch(void) {
    snprintf(dir, sizeof dir, "%s/dxl-test-inno-%ld", dxl_test_tmp(), dxl_os_pid());
    dxl_fs_remove_tree(dir);
    dxl_path_mkdirs(dir);
}

static uint8_t *pattern(size_t n, unsigned seed) {
    uint8_t *p = malloc(n ? n : 1);
    uint32_t x = seed * 2654435761u + 1;
    for (size_t i = 0; i < n; i++) {
        x = x * 1103515245u + 12345u;
        p[i] = (uint8_t)(x >> 16);
    }
    return p;
}

typedef struct {
    size_t   whole;
    uint64_t bytes;
} tally;

static int counted(void *ctx, size_t entry, const uint8_t *bytes, size_t n) {
    (void)entry;
    tally *t = ctx;
    if (!bytes) t->whole++;
    else t->bytes += n;
    return 0;
}

/* in's data read: whether all of it came, each entry whole. */
static int read_whole(const dxl_inno *in, dxl_err *e) {
    tally t = { 0, 0 };
    uint64_t want = 0;
    for (size_t k = 0; k < in->data_count; k++) want += in->data[k].size;
    return dxl_inno_read(in, NULL, counted, &t, e) == 0 && t.whole == in->data_count && t.bytes == want;
}

static void test_layouts(void) {
    static const struct { const char *text; uint32_t layout; } kinds[] = {
        { "Inno Setup Setup Data (5.5.7) (u)", DXL_INNO_V(5, 5, 7, 0) },
        { "Inno Setup Setup Data (5.5.7) (u)", DXL_INNO_V(5, 6, 0, 0) },
        { "Inno Setup Setup Data (5.6.2) (u)", DXL_INNO_V(5, 6, 2, 0) },
        { "Inno Setup Setup Data (6.0.0) (u)", DXL_INNO_V(6, 0, 0, 0) },
        { "Inno Setup Setup Data (6.1.0) (u)", DXL_INNO_V(6, 1, 0, 0) },
        { "Inno Setup Setup Data (6.3.0)", DXL_INNO_V(6, 3, 0, 0) },
    };
    uint8_t *exe = pattern(70000, 1), *core = pattern(200001, 2), *dx = pattern(5000, 3), *botva = pattern(300, 4),
            *ico = pattern(1000, 5);
    const iw_file files[] = {
        { "{app}\\System\\DeusEx.exe", exe, 70000, 0 },
        { "System\\Core.u", core, 200001, 3 },
        { "__redist\\DirectX\\dxsetup.exe", dx, 5000, 1 },
        { "{tmp}\\botva2.dll", botva, 300, 0 },
        { "{app}\\goggame-1207658995.ico", ico, 1000, 0 },
    };
    scratch();
    for (size_t k = 0; k < sizeof kinds / sizeof *kinds; k++) {
        for (int lz = 0; lz < 2; lz++) {
            iw_setup s = { kinds[k].text, kinds[k].layout, "Deus Ex GOTY", "GOG.com", lz };
            char path[600];
            snprintf(path, sizeof path, "%s/%zu-%d.exe", dir, k, lz);
            CHECK_INT(iw_write(path, &s, files, sizeof files / sizeof *files), 0);
            dxl_inno in;
            dxl_err e;
            if (dxl_inno_open(path, &in, &e) != 0) {
                fprintf(stderr, "  %s: %s\n", path, dxl_err_msg(&e));
                CHECK(!"opened");
                continue;
            }
            CHECK_INT(in.layout, kinds[k].layout);
            CHECK_STR(in.version, kinds[k].text);
            CHECK_STR(in.app_name, "Deus Ex GOTY");
            CHECK(in.gog);
            CHECK_INT(in.file_count, 7);   /* Core.u's three parts each an entry */
            CHECK_INT(in.data_count, 7);
            CHECK_STR(in.files[0].dest, "{app}\\System\\DeusEx.exe");
            CHECK(read_whole(&in, &e));
            dxl_inno_free(&in);
        }
    }
    free(exe);
    free(core);
    free(dx);
    free(botva);
    free(ico);
    dxl_fs_remove_tree(dir);
}

/* stream decoded 777 bytes at a time: whether it gives want, whole. */
static int gives(dxl_decode_kind kind, const iw_buf *stream, const uint8_t *want, size_t n) {
    dxl_decoder *d = dxl_decoder_new(kind);
    uint8_t *out = malloc(n + 16);
    const uint8_t *p = stream->b;
    size_t left = stream->n, got = 0, made;
    dxl_err e;
    int r;
    do {
        size_t step = left < 777 ? left : 777, before = step;
        r = dxl_decoder_run(d, &p, &step, out + got, n + 16 - got, &made, &e);
        left -= before - step;
        got += made;
    } while (r == 0 && (made || left));
    int ok = r == 1 && got == n && !memcmp(out, want, n);
    free(out);
    dxl_decoder_free(d);
    return ok;
}

/* The writer's streams of stored chunks and blocks, as the tests'
 * installers carry them: 200000 bytes, LZMA2's chunks and zlib's blocks
 * each at most 64 KiB; an empty zlib stream. */
static void test_stored(void) {
    size_t n = 200000;
    uint8_t *data = malloc(n);
    for (size_t i = 0; i < n; i++) data[i] = (uint8_t)(i * 7 + i / 300);
    iw_buf lz = { 0 }, z = { 0 }, empty = { 0 };
    iw_lzma2(&lz, data, n);
    iw_zlib(&z, data, n);
    iw_zlib(&empty, data, 0);
    CHECK(gives(DXL_DECODE_LZMA2, &lz, data, n));
    CHECK(gives(DXL_DECODE_ZLIB, &z, data, n));
    CHECK(gives(DXL_DECODE_ZLIB, &empty, data, 0));
    free(lz.b);
    free(z.b);
    free(empty.b);
    free(data);
}

/* buf undone in pieces of size piece, as dxl_inno_read hands them: the
 * bytes an opcode near a piece's end holds back come again first in the
 * next. */
static void undo_in_pieces(uint8_t *buf, size_t n, size_t piece) {
    uint8_t *out = malloc(n), *work = malloc(piece + 8);
    dxl_inno_callfilter f = { 0 };
    size_t at = 0, held = 0, made = 0;
    while (at < n || held) {
        size_t take = n - at < piece ? n - at : piece;
        memcpy(work + held, buf + at, take);
        at += take;
        size_t len = held + take, done = dxl_inno_callfilter_run(&f, work, len, at == n);
        memcpy(out + made, work, done);
        made += done;
        held = len - done;
        memmove(work, work + done, held);
        if (at == n && held == 0) break;
    }
    CHECK_INT(made, n);
    memcpy(buf, out, n);
    free(out);
    free(work);
}

/* Two calls undone by hand: CALL +0 at 0, kept as 5 (its end), made 0
 * again; CALL 0, kept as 0, made -5 again, its high byte flipped back to
 * FF. A high byte neither 00 nor FF was never filtered. Then 300000 bytes
 * dense with E8 and E9, across four 64 KiB boundaries: the same in pieces
 * of any size as whole. */
static void test_callfilter(void) {
    uint8_t a[] = { 0xe8, 0x05, 0x00, 0x00, 0x00 }, b[] = { 0xe8, 0x00, 0x00, 0x00, 0x00 },
            c[] = { 0xe8, 0x01, 0x02, 0x03, 0x04 };
    static const uint8_t want_a[] = { 0xe8, 0x00, 0x00, 0x00, 0x00 }, want_b[] = { 0xe8, 0xfb, 0xff, 0xff, 0xff },
                         want_c[] = { 0xe8, 0x01, 0x02, 0x03, 0x04 };
    dxl_inno_callfilter f = { 0 };
    CHECK_INT(dxl_inno_callfilter_run(&f, a, sizeof a, 1), 5);
    CHECK(!memcmp(a, want_a, 5));
    f.pos = 0;
    dxl_inno_callfilter_run(&f, b, sizeof b, 1);
    CHECK(!memcmp(b, want_b, 5));
    f.pos = 0;
    dxl_inno_callfilter_run(&f, c, sizeof c, 1);
    CHECK(!memcmp(c, want_c, 5));

    const size_t n = 300000;
    uint8_t *code = pattern(n, 9), *whole = malloc(n), *piecewise = malloc(n);
    for (size_t i = 0; i < n; i++) {
        if (i % 7 == 0) code[i] = (uint8_t)(0xe8 + (i / 7) % 2);
        if (i % 7 == 4) code[i] = i % 3 ? 0x00 : 0xff;
    }
    memcpy(whole, code, n);
    f.pos = 0;
    CHECK_INT(dxl_inno_callfilter_run(&f, whole, n, 1), n);
    static const size_t pieces[] = { 1, 3, 5, 4096, 65536, 65537 };
    for (size_t k = 0; k < sizeof pieces / sizeof *pieces; k++) {
        memcpy(piecewise, code, n);
        undo_in_pieces(piecewise, n, pieces[k]);
        if (memcmp(piecewise, whole, n) != 0) fprintf(stderr, "  pieces of %zu differ\n", pieces[k]);
        CHECK(!memcmp(piecewise, whole, n));
    }
    free(code);
    free(whole);
    free(piecewise);
}

/* Not there; a text, no program; an installer cut short. */
static void test_refused(void) {
    dxl_inno in;
    dxl_err e;
    char path[600];
    scratch();
    snprintf(path, sizeof path, "%s/none.exe", dir);
    CHECK_INT(dxl_inno_open(path, &in, &e), -1);
    snprintf(path, sizeof path, "%s/text.exe", dir);
    FILE *f = fopen(path, "wb");
    fputs("not an installer\n", f);
    fclose(f);
    CHECK_INT(dxl_inno_open(path, &in, &e), -1);
    CHECK(strstr(dxl_err_msg(&e), "no installer of Inno Setup's") != NULL);
    /* The stand-in's installer, its last 40000 bytes cut off: its data
     * runs past the file's end. */
    snprintf(path, sizeof path, "%s/cut.exe", dir);
    CHECK_INT(iw_deus_ex(path, 0, NULL), 0);
    size_t len = 0;
    char *bytes = slurp(path, &len);
    f = fopen(path, "wb");
    fwrite(bytes, 1, len - 40000, f);
    fclose(f);
    free(bytes);
    int opened = dxl_inno_open(path, &in, &e) == 0;
    if (opened) {
        CHECK(!read_whole(&in, &e));
        dxl_inno_free(&in);
    }
    dxl_fs_remove_tree(dir);
}

/* Inno Setup's own installers: each read whole, every SHA-1 matching; 6.4's
 * refused, its layout not read. */
static void test_corpus(void) {
    DIR *d = opendir(DXL_INNO_CORPUS);
    struct dirent *de;
    int seen = 0;
    while (d && (de = readdir(d))) {
        size_t len = strlen(de->d_name);
        if (strncmp(de->d_name, "innosetup-", 10) != 0 || len < 4 || strcmp(de->d_name + len - 4, ".exe") != 0) continue;
        seen++;
        char *path = dxl_path_join(DXL_INNO_CORPUS, de->d_name);
        dxl_inno in;
        dxl_err e;
        int opened = dxl_inno_open(path, &in, &e) == 0;
        if (!strncmp(de->d_name, "innosetup-6.4", 13)) {
            printf("  %s: %s\n", de->d_name, opened ? "read" : dxl_err_msg(&e));
            CHECK(!opened);
        } else {
            CHECK(opened);
            if (opened) {
                int whole = read_whole(&in, &e);
                printf("  %s: %s, layout %08x, %zu files: %s\n", de->d_name, in.version, in.layout, in.file_count,
                       whole ? "read whole" : dxl_err_msg(&e));
                CHECK(whole);
                dxl_inno_free(&in);
            } else {
                printf("  %s: %s\n", de->d_name, dxl_err_msg(&e));
            }
        }
        free(path);
    }
    if (d) closedir(d);
    if (!seen) SKIP_PART("no innosetup-*.exe in " DXL_INNO_CORPUS ": scripts/dx.sh deps linux-x86_64 fetches them");
}

TEST_MAIN_BEGIN
    if (argc > 1 && !strcmp(argv[1], "--corpus")) {
        RUN(test_corpus);
    } else {
        RUN(test_layouts);
        RUN(test_stored);
        RUN(test_callfilter);
        RUN(test_refused);
    }
TEST_MAIN_END
