/* An installer as Inno Setup lays one out, written for the tests: a PE
 * whose resources hold the setup loader's table, the setup's headers in
 * stored blocks, and every file's bytes in one chunk -- stored, or as LZMA2
 * of stored chunks -- the way core/inno.c reads them; GOG's file parts as
 * GOG's installers carry them, each a zlib stream (of stored blocks here),
 * named in BeforeInstall and AfterInstall. No byte of Inno Setup's or of
 * GOG's is in it. The game's files never are: a test writes what it
 * needs. */
#ifndef DXL_TEST_INNO_WRITER_H
#define DXL_TEST_INNO_WRITER_H

#include "core/inno.h"
#include "core/sha1.h"

#include <zlib.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char    *dest;    /* parts 0: Inno's DestName, "{app}\System\Core.u"; else the
                               path GOG's BeforeInstall names, "System\Core.u" */
    const uint8_t *bytes;
    size_t         size;
    int            parts;   /* 0: a file of its own; n: GOG's n file parts */
} iw_file;

typedef struct {
    const char *version;    /* "Inno Setup Setup Data (5.6.2) (u)" */
    uint32_t    layout;     /* DXL_INNO_V(5, 6, 2, 0) */
    const char *app_name;   /* "Deus Ex GOTY" */
    const char *publisher;  /* "GOG.com" */
    int         lzma2;      /* the chunk LZMA2 (of stored chunks), else stored */
} iw_setup;

typedef struct {
    uint8_t *b;
    size_t   n, cap;
} iw_buf;

static inline void iw_put(iw_buf *o, const void *p, size_t n) {
    if (o->n + n > o->cap) {
        while (o->n + n > o->cap) o->cap = o->cap ? o->cap * 2 : 4096;
        o->b = realloc(o->b, o->cap);
    }
    if (n) memcpy(o->b + o->n, p, n);
    o->n += n;
}
static inline void iw_zeros(iw_buf *o, size_t n) {
    static const uint8_t z[64];
    while (n) {
        size_t k = n < sizeof z ? n : sizeof z;
        iw_put(o, z, k);
        n -= k;
    }
}
static inline void iw_8(iw_buf *o, uint8_t v) { iw_put(o, &v, 1); }
static inline void iw_16(iw_buf *o, uint16_t v) {
    uint8_t q[2] = { (uint8_t)v, (uint8_t)(v >> 8) };
    iw_put(o, q, 2);
}
static inline void iw_32(iw_buf *o, uint32_t v) {
    uint8_t q[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };
    iw_put(o, q, 4);
}
static inline void iw_64(iw_buf *o, uint64_t v) {
    iw_32(o, (uint32_t)v);
    iw_32(o, (uint32_t)(v >> 32));
}
static inline void iw_set32(iw_buf *o, size_t at, uint32_t v) {
    o->b[at] = (uint8_t)v;
    o->b[at + 1] = (uint8_t)(v >> 8);
    o->b[at + 2] = (uint8_t)(v >> 16);
    o->b[at + 3] = (uint8_t)(v >> 24);
}
/* A string as Inno keeps its text: 4 bytes of length, then UTF-16LE (the
 * tests' text is ASCII). */
static inline void iw_text(iw_buf *o, const char *s) {
    size_t n = s ? strlen(s) : 0;
    iw_32(o, (uint32_t)(2 * n));
    for (size_t i = 0; i < n; i++) iw_16(o, (uint8_t)s[i]);
}
static inline void iw_empty(iw_buf *o, int n) {
    while (n-- > 0) iw_32(o, 0);
}

/* A block of the headers: its CRC'd header, then its bytes stored, in
 * pieces of 4 KiB each after its CRC-32. */
static inline void iw_block(iw_buf *o, const iw_buf *in) {
    size_t pieces = (in->n + 4095) / 4096;
    uint8_t h[5];
    uint32_t stored = (uint32_t)(in->n + 4 * pieces);
    h[0] = (uint8_t)stored;
    h[1] = (uint8_t)(stored >> 8);
    h[2] = (uint8_t)(stored >> 16);
    h[3] = (uint8_t)(stored >> 24);
    h[4] = 0;
    iw_32(o, (uint32_t)crc32(0, h, 5));
    iw_put(o, h, 5);
    for (size_t at = 0; at < in->n; at += 4096) {
        size_t k = in->n - at < 4096 ? in->n - at : 4096;
        iw_32(o, (uint32_t)crc32(0, in->b + at, (uInt)k));
        iw_put(o, in->b + at, k);
    }
}

/* A zlib stream of stored blocks: GOG's part, packed as zlib packs nothing. */
static inline void iw_zlib(iw_buf *o, const uint8_t *p, size_t n) {
    iw_8(o, 0x78);
    iw_8(o, 0x01);
    size_t at = 0;
    do {
        size_t k = n - at < 65535 ? n - at : 65535;
        iw_8(o, at + k == n);
        iw_16(o, (uint16_t)k);
        iw_16(o, (uint16_t)~k);
        iw_put(o, p + at, k);
        at += k;
    } while (at < n);
    uint32_t a = (uint32_t)adler32(1, p, (uInt)n);
    uint8_t be[4] = { (uint8_t)(a >> 24), (uint8_t)(a >> 16), (uint8_t)(a >> 8), (uint8_t)a };
    iw_put(o, be, 4);
}

/* LZMA2 as Inno frames it: the dictionary's byte (1 MiB), the bytes in
 * stored chunks of 64 KiB at most, the first resetting the dictionary, then
 * the end. */
static inline void iw_lzma2(iw_buf *o, const uint8_t *p, size_t n) {
    iw_8(o, 16);
    for (size_t at = 0; at < n;) {
        size_t k = n - at < 65536 ? n - at : 65536;
        iw_8(o, at == 0 ? 1 : 2);
        iw_8(o, (uint8_t)((k - 1) >> 8));
        iw_8(o, (uint8_t)(k - 1));
        iw_put(o, p + at, k);
        at += k;
    }
    iw_8(o, 0);
}

/* The header's options: as many flags as core/inno.c counts for layout v,
 * all clear. */
static inline size_t iw_option_bytes(uint32_t v) {
    int n = 39;                                /* those of every layout read */
    if (v < DXL_INNO_V(6, 4, 0, 1)) n += 5;    /* the window's four, BackColorHorizontal */
    if (v < DXL_INNO_V(5, 6, 1, 0)) n += 2;    /* ChangesAssociations, ChangesEnvironment */
    if (v >= DXL_INNO_V(5, 5, 7, 0)) n += 1;   /* ForceCloseApplications */
    if (v >= DXL_INNO_V(6, 0, 0, 0)) n += 3;   /* AppNameHasConsts, UsePreviousPrivileges, WizardResizable */
    if (v >= DXL_INNO_V(6, 3, 0, 0)) n += 1;   /* UninstallLogging */
    size_t k = ((size_t)n + 7) / 8;
    return k == 3 ? 4 : k;
}

/* One entry of the data: the place of its bytes in the chunk. */
typedef struct {
    size_t          offset, size;
    const uint8_t  *bytes;
    iw_buf          own;   /* a part's zlib stream */
} iw_data;

/* path written; 0, or -1 when it could not be. */
static inline int iw_write(const char *path, const iw_setup *s, const iw_file *files, size_t n) {
    const uint32_t v = s->layout;
    size_t ndata = 0, nentries = 0;
    for (size_t i = 0; i < n; i++) {
        ndata += files[i].parts ? (size_t)files[i].parts : 1;
        nentries += files[i].parts ? (size_t)files[i].parts : 1;
    }
    iw_data *d = calloc(ndata ? ndata : 1, sizeof *d);
    iw_buf chunk = { 0 }, plain = { 0 };

    /* The data: each file's bytes, or each of its parts' zlib streams, one
     * after the other in one chunk. */
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        const iw_file *f = &files[i];
        if (!f->parts) {
            d[k].bytes = f->bytes;
            d[k].size = f->size;
            k++;
            continue;
        }
        for (int p = 0; p < f->parts; p++) {
            size_t each = f->size / (size_t)f->parts;
            size_t from = each * (size_t)p, len = p == f->parts - 1 ? f->size - from : each;
            iw_zlib(&d[k].own, f->bytes + from, len);
            d[k].bytes = d[k].own.b;
            d[k].size = d[k].own.n;
            k++;
        }
    }
    for (size_t j = 0; j < ndata; j++) {
        d[j].offset = plain.n;
        iw_put(&plain, d[j].bytes, d[j].size);
    }
    if (s->lzma2) iw_lzma2(&chunk, plain.b, plain.n);
    else iw_put(&chunk, plain.b, plain.n);

    /* The first block: the setup's header, then its files. */
    iw_buf h = { 0 };
    iw_text(&h, s->app_name);             /* AppName */
    iw_empty(&h, 3);                      /* AppVerName, AppId, AppCopyright */
    iw_text(&h, s->publisher);            /* AppPublisher */
    iw_empty(&h, 4);                      /* the publisher's URL, support phone, support URL, updates URL */
    iw_text(&h, "1.112fm");               /* AppVersion */
    iw_empty(&h, 17);
    if (v >= DXL_INNO_V(5, 5, 6, 0)) iw_empty(&h, 1);
    if (v >= DXL_INNO_V(5, 6, 1, 0)) iw_empty(&h, 2);
    if (v >= DXL_INNO_V(6, 3, 0, 0)) iw_empty(&h, 2);
    iw_empty(&h, 4);                      /* licence, info before and after, compiled code */
    uint32_t counts[16] = { 0 };
    counts[7] = (uint32_t)nentries;       /* files */
    counts[8] = (uint32_t)ndata;          /* data entries */
    for (int i = 0; i < 16; i++) iw_32(&h, counts[i]);
    iw_zeros(&h, 20);                     /* MinVersion, OnlyBelowVersion */
    if (v < DXL_INNO_V(6, 4, 0, 1)) iw_zeros(&h, 8);
    if (v < DXL_INNO_V(5, 5, 7, 0)) iw_zeros(&h, 4);
    if (v >= DXL_INNO_V(6, 0, 0, 0)) iw_zeros(&h, 9);
    if (v >= DXL_INNO_V(5, 5, 7, 0)) iw_zeros(&h, 1);
    iw_zeros(&h, 20 + 8);                 /* the password's hash and salt */
    iw_64(&h, 0);                         /* ExtraDiskSpaceRequired */
    iw_32(&h, 1);                         /* SlicesPerDisk */
    iw_zeros(&h, 3);
    if (v >= DXL_INNO_V(5, 7, 0, 0)) iw_zeros(&h, 1);
    iw_zeros(&h, 2);
    iw_8(&h, s->lzma2 ? DXL_INNO_LZMA2 : DXL_INNO_STORED);
    if (v < DXL_INNO_V(6, 3, 0, 0)) iw_zeros(&h, 2);
    iw_zeros(&h, 2);
    iw_64(&h, 0);                         /* UninstallDisplaySize */
    iw_zeros(&h, iw_option_bytes(v));
    k = 0;
    for (size_t i = 0; i < n; i++) {
        const iw_file *f = &files[i];
        int parts = f->parts ? f->parts : 1;
        for (int p = 0; p < parts; p++, k++) {
            char dest[600], before[700] = "", after[200] = "";
            if (!f->parts) {
                snprintf(dest, sizeof dest, "%s", f->dest);
            } else {
                snprintf(dest, sizeof dest, "{tmp}\\part%zu", k);
                if (p == 0)
                    snprintf(before, sizeof before, "before_install('%032d', '%s', %d)", 0, f->dest, f->parts);
                size_t each = f->size / (size_t)f->parts;
                size_t len = p == f->parts - 1 ? f->size - each * (size_t)p : each;
                snprintf(after, sizeof after, "after_install('%032d', '%zu', '%zu')", 0, d[k].size, len);
            }
            iw_empty(&h, 1);              /* SourceFilename */
            iw_text(&h, dest);
            iw_empty(&h, 2 + 4);          /* font, assembly; Components, Tasks, Languages, Check */
            iw_text(&h, after);
            iw_text(&h, before);
            iw_zeros(&h, 20);
            iw_32(&h, (uint32_t)k);       /* LocationEntry */
            iw_32(&h, 0);                 /* Attribs */
            iw_64(&h, 0);                 /* ExternalSize */
            iw_16(&h, 0xffff);            /* PermissionsEntry: none */
            iw_zeros(&h, 4);              /* Options */
            iw_8(&h, 0);                  /* FileType: the app's */
        }
    }
    for (int i = 0; i < 2; i++) {         /* the wizard's images, large and small: one each, which tells
                                             5.6.0's layout (a count of them first) from 5.5.7's */
        if (v >= DXL_INNO_V(5, 6, 0, 0)) iw_32(&h, 1);
        iw_32(&h, 3);
        iw_put(&h, "BMP", 3);
    }

    /* The second block: each data entry. */
    iw_buf e = { 0 };
    for (size_t j = 0; j < ndata; j++) {
        uint8_t sha[20];
        dxl_sha1 c;
        dxl_sha1_init(&c);
        dxl_sha1_update(&c, d[j].bytes, d[j].size);
        dxl_sha1_final(&c, sha);
        iw_32(&e, 0);                     /* FirstSlice */
        iw_32(&e, 0);                     /* LastSlice */
        iw_32(&e, 0);                     /* StartOffset: the chunk, at the data's start */
        iw_64(&e, d[j].offset);
        iw_64(&e, d[j].size);
        iw_64(&e, chunk.n);
        iw_put(&e, sha, 20);
        iw_zeros(&e, 8 + 4 + 4);
        iw_16(&e, s->lzma2 ? 0x80 : 0);   /* ChunkCompressed */
        if (v >= DXL_INNO_V(6, 3, 0, 0)) iw_8(&e, 0);
    }

    /* The exe: its headers, the resource that is the loader's table, the
     * setup's headers at 0x300, its data after them. */
    iw_buf x = { 0 };
    iw_zeros(&x, 0x200);
    memcpy(x.b, "MZ", 2);
    iw_set32(&x, 0x3c, 0x40);
    memcpy(x.b + 0x40, "PE\0\0", 4);
    x.b[0x44] = 0x4c;                     /* i386 */
    x.b[0x45] = 0x01;
    x.b[0x46] = 1;                        /* one section */
    x.b[0x54] = 224;                      /* the optional header's size */
    x.b[0x56] = 0x02;
    x.b[0x57] = 0x01;
    x.b[0x58] = 0x0b;                     /* PE32 */
    x.b[0x59] = 0x01;
    iw_set32(&x, 0x58 + 92, 16);          /* data directories */
    iw_set32(&x, 0x58 + 112, 0x1000);     /* the resources' RVA... */
    iw_set32(&x, 0x58 + 116, 0x84);       /* ...and size */
    memcpy(x.b + 0x138, ".rsrc", 5);
    iw_set32(&x, 0x138 + 8, 0x84);        /* VirtualSize */
    iw_set32(&x, 0x138 + 12, 0x1000);     /* VirtualAddress */
    iw_set32(&x, 0x138 + 16, 0x84);       /* SizeOfRawData */
    iw_set32(&x, 0x138 + 20, 0x200);      /* PointerToRawData */
    iw_set32(&x, 0x138 + 36, 0x40000040);
    /* The resources: RT_RCDATA, 11111, a language, the table's place. */
    static const uint32_t dirs[3][2] = { { 10, 0x80000018 }, { 11111, 0x80000030 }, { 0, 0x48 } };
    iw_zeros(&x, 0x84);
    for (int i = 0; i < 3; i++) {
        uint8_t *dir = x.b + 0x200 + 0x18 * (size_t)i;
        dir[14] = 1;                      /* one entry, by id */
        iw_set32(&x, 0x200 + 0x18 * (size_t)i + 16, dirs[i][0]);
        iw_set32(&x, 0x200 + 0x18 * (size_t)i + 20, dirs[i][1]);
    }
    iw_set32(&x, 0x248, 0x1000 + 0x58);   /* the table's RVA */
    iw_set32(&x, 0x24c, 44);
    iw_zeros(&x, 0x300 - x.n);
    size_t headers = x.n;
    char version[64] = { 0 };
    snprintf(version, sizeof version, "%s", s->version);
    iw_put(&x, version, 64);
    iw_block(&x, &h);
    iw_block(&x, &e);
    size_t data = x.n;
    iw_put(&x, "zlb\x1a", 4);
    iw_put(&x, chunk.b, chunk.n);
    static const uint8_t magic[12] = { 'r', 'D', 'l', 'P', 't', 'S', 0xcd, 0xe6, 0xd7, '{', 0x0b, '*' };
    uint8_t *t = x.b + 0x258;
    memcpy(t, magic, 12);
    iw_set32(&x, 0x258 + 12, 1);          /* revision */
    iw_set32(&x, 0x258 + 32, (uint32_t)headers);
    iw_set32(&x, 0x258 + 36, (uint32_t)data);
    iw_set32(&x, 0x258 + 40, (uint32_t)crc32(0, t, 40));

    FILE *out = fopen(path, "wb");
    int rc = out && fwrite(x.b, 1, x.n, out) == x.n ? 0 : -1;
    if (out && fclose(out) != 0) rc = -1;
    for (size_t j = 0; j < ndata; j++) free(d[j].own.b);
    free(d);
    free(chunk.b);
    free(plain.b);
    free(h.b);
    free(e.b);
    free(x.b);
    return rc;
}

/* ---- a stand-in Deus Ex, as GOG's installer carries the game ------------ */

/* A package's header alone, of version 68, by its GUID's four words: what
 * core/install.c knows the game's Core.u, Engine.u and DeusEx.u by. */
static inline void iw_package(uint8_t out[60], const uint32_t guid[4]) {
    uint32_t w[15] = { 0x9E2A83C1u, 68, 1, 0, 0, 0, 0, 0, 0, guid[0], guid[1], guid[2], guid[3], 0, 0 };
    for (int i = 0; i < 15; i++)
        for (int k = 0; k < 4; k++) out[i * 4 + k] = (uint8_t)(w[i] >> (8 * k));
}

#define IW_DEUS_EX_FILES 14

/* The stand-in's files, into out (IW_DEUS_EX_FILES of them): {app}'s --
 * DeusEx.exe and the rest of a byte, Default.ini and DefUser.ini from the
 * folder inis (NULL: of a byte), an empty ReadMe -- 1112fm's packages
 * (core/gamedb.c's GUIDs) and a song of 100003 bytes in GOG's file parts;
 * and beside them none of the game's: GOG's redistributables, the
 * installer's own and Windows'. Their bytes are the writer's, kept until
 * the next call. */
static inline size_t iw_deus_ex_files(iw_file *out, const char *inis) {
    static const uint32_t core[4] = { 0xBFC9A4E4u, 0x44E3B749u, 0xB688A995u, 0x29BD75C1u };
    static const uint32_t engine[4] = { 0x51EA2E91u, 0x4B953003u, 0x5CB94784u, 0xFF411102u };
    static const uint32_t deusex[4] = { 0xCADECA6Bu, 0x4EB3B7FFu, 0x1F0CB592u, 0x21ECCC8Eu };
    static const char *const ini_names[2] = { "Default.ini", "DefUser.ini" };
    static uint8_t pc[60], pe[60], pd[60], song[100003], x[1] = { 'x' };
    static uint8_t *ini[2];
    static size_t ini_len[2];
    iw_package(pc, core);
    iw_package(pe, engine);
    iw_package(pd, deusex);
    for (size_t i = 0; i < sizeof song; i++) song[i] = (uint8_t)(i * 31 + i / 977);
    for (int i = 0; i < 2; i++) {
        free(ini[i]);
        ini[i] = NULL;
        char p[1024];
        snprintf(p, sizeof p, "%s/%s", inis ? inis : "", ini_names[i]);
        FILE *f = inis ? fopen(p, "rb") : NULL;
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        ini[i] = malloc(n > 0 ? (size_t)n : 1);
        ini_len[i] = n > 0 ? fread(ini[i], 1, (size_t)n, f) : 0;
        fclose(f);
    }
    const iw_file files[IW_DEUS_EX_FILES] = {
        { "{app}\\System\\DeusEx.exe", x, 1, 0 },
        { "{app}\\System\\Extension.u", x, 1, 0 },
        { "{app}\\System\\DeusExUI.u", x, 1, 0 },
        { "{app}\\System\\Default.ini", ini[0] ? ini[0] : x, ini[0] ? ini_len[0] : 1, 0 },
        { "{app}\\System\\DefUser.ini", ini[1] ? ini[1] : x, ini[1] ? ini_len[1] : 1, 0 },
        { "{app}\\Maps\\DX.dx", x, 1, 0 },
        { "System\\Core.u", pc, 60, 1 },
        { "System\\Engine.u", pe, 60, 2 },
        { "System\\DeusEx.u", pd, 60, 1 },
        { "Music\\Song.umx", song, sizeof song, 3 },
        { "__redist\\DirectX\\DXSETUP.exe", x, 1, 1 },
        { "{tmp}\\botva2.dll", x, 1, 0 },
        { "{commonappdata}\\GOG.com\\supportInstaller\\uninstall.dll", x, 1, 0 },
        { "{app}\\Help\\ReadMe.htm", x, 0, 0 },
    };
    memcpy(out, files, sizeof files);
    return IW_DEUS_EX_FILES;
}

/* GOG's installer of the stand-in, written to path as GOG's 5.6.2 lays it
 * out (lzma2: its chunk LZMA2's, else stored); 0, or -1. */
static inline int iw_deus_ex(const char *path, int lzma2, const char *inis) {
    iw_file f[IW_DEUS_EX_FILES];
    size_t n = iw_deus_ex_files(f, inis);
    iw_setup s = { "Inno Setup Setup Data (5.6.2) (u)", DXL_INNO_V(5, 6, 2, 0), "Deus Ex GOTY", "GOG.com", lzma2 };
    return iw_write(path, &s, f, n);
}

#endif
