/* Inno Setup's installers, read: setup_*.exe as GOG makes them, and as Inno
 * Setup's own are. What is read, in this order:
 *
 *   the loader's table: the exe's resource RT_RCDATA 11111, 44 bytes -- a
 *     magic, then where the setup's headers and its data begin in the exe,
 *     the table's CRC-32 last
 *   at the headers' start, the data version, 64 bytes of text: "Inno Setup
 *     Setup Data (5.6.2) (u)"; then two blocks, each a CRC-32'd header of 5
 *     bytes and its bytes in 4 KiB pieces, a piece's CRC-32 before it,
 *     LZMA-packed or stored: the first holds the setup's header and its
 *     entries (languages ... files ... uninstall runs, then the wizard's
 *     images), the second each file's data entry
 *   each data entry's bytes, in a chunk ("zlb\x1a", then the chunk packed
 *     with the setup's compression, LZMA2 or LZMA or zlib, or stored) at its
 *     place past the data's start; an exe or a DLL with its x86 calls
 *     filtered, undone here
 *
 * The layouts read are data versions 5.5.0 to 6.3.x, unicode, all in the one
 * exe, not encrypted; another is refused, saying why. "5.5.7 (u)" names two
 * layouts, 5.5.7's and 5.6.0's: each is tried, the one whose blocks end
 * where it does taken. Each field and its version is in inno.c, as
 * innoextract (Daniel Scharrer's, zlib licence) reads them, in our words.
 * Nothing is written. */
#ifndef DXL_INNO_H
#define DXL_INNO_H

#include "core/common.h"

#include <stddef.h>
#include <stdint.h>

/* A data version as a number: 5.6.2 is DXL_INNO_V(5, 6, 2, 0). */
#define DXL_INNO_V(a, b, c, d) ((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | (uint32_t)(c) << 8 | (uint32_t)(d))
#define DXL_INNO_NONE 0xffffffffu

enum { DXL_INNO_STORED, DXL_INNO_ZLIB, DXL_INNO_BZIP2, DXL_INNO_LZMA1, DXL_INNO_LZMA2 };

typedef struct {
    char    *dest;            /* where it goes, as the installer names it: "{app}\System\Core.u", UTF-8 */
    char    *before_install;  /* the Pascal it calls before and after it is installed, UTF-8: GOG's */
    char    *after_install;   /* file parts are named in them (core/installer.c) */
    uint32_t data;            /* its data entry, DXL_INNO_NONE for none */
    int      user_file;       /* 0: the uninstaller's exe, the installer's own */
} dxl_inno_file;

typedef struct {
    uint32_t slice;           /* the slice its chunk begins in */
    uint32_t chunk;           /* the chunk's place past the data's start */
    uint64_t chunk_size;      /* its bytes past its magic */
    uint64_t offset, size;    /* the file's bytes in the chunk, decoded */
    uint8_t  sha1[20];
    int      compressed;      /* the chunk packed with the setup's compression, else stored */
    int      call_filter;     /* its x86 calls filtered */
} dxl_inno_data;

typedef struct {
    char          *path;
    char           version[65];   /* "Inno Setup Setup Data (5.6.2) (u)" */
    uint32_t       layout;        /* the layout it was read as */
    char          *app_name, *app_version, *app_publisher;
    int            gog;           /* GOG's: its publisher or its addresses name gog.com */
    int            compression;   /* DXL_INNO_* */
    uint32_t       data_start;    /* the setup's data's place in the exe */
    dxl_inno_file *files;
    size_t         file_count;
    dxl_inno_data *data;
    size_t         data_count;
} dxl_inno;

/* path read: 0, or -1 with why -- no installer of Inno Setup's, a layout
 * not read here, files in .bin files beside it, encrypted, damaged. */
int  dxl_inno_open(const char *path, dxl_inno *out, dxl_err *err);
void dxl_inno_free(dxl_inno *in);

/* Each wanted data entry's bytes (wanted: a byte for each entry, NULL for
 * all), in the order they are in the data: handed to piece in pieces, the
 * x86 call filter undone, then (entry, NULL, 0) once it is whole and its
 * SHA-1 is the installer's. A chunk with nothing wanted is not read. 0
 * when all are done; 1 when piece stopped it, returning nonzero; -1 with
 * why when the file cannot be read or is damaged. */
typedef int (*dxl_inno_piece)(void *ctx, size_t entry, const uint8_t *bytes, size_t n);
int dxl_inno_read(const dxl_inno *in, const uint8_t *wanted, dxl_inno_piece piece, void *ctx, dxl_err *err);

/* Inno Setup's x86 call filter (5.3.9 and later) undone in place on buf,
 * the file's bytes from f->pos on: an E8 or E9 (CALL, JMP) whose address's
 * high byte is 00 or FF, and that does not run into the next 64 KiB of the
 * file, has its absolute address made relative to the instruction's end
 * again, the high byte flipped back where bit 23 is set. Returns the bytes
 * done: all but an opcode whose 4 address bytes run past buf's end, which
 * come again at the start of the next piece; last, the file's end, does
 * them all. */
typedef struct { uint32_t pos; } dxl_inno_callfilter;
size_t dxl_inno_callfilter_run(dxl_inno_callfilter *f, uint8_t *buf, size_t len, int last);

#endif
