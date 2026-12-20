/* The streams an installer's files are packed in, decoded a piece at a
 * time: LZMA and LZMA2 as Inno Setup frames them -- five bytes of LZMA's
 * properties before its stream, one byte of LZMA2's dictionary before its
 * -- by the LZMA SDK's decoders, and zlib's, as GOG's file parts are, by
 * zlib. Nothing is read or written but what the caller hands over. */
#ifndef DXL_DECODE_H
#define DXL_DECODE_H

#include "core/common.h"

#include <stddef.h>
#include <stdint.h>

typedef enum {
    DXL_DECODE_STORED,   /* as it is */
    DXL_DECODE_ZLIB,     /* zlib's stream, or gzip's */
    DXL_DECODE_LZMA1,    /* Inno's: 5 bytes of properties, then LZMA's stream */
    DXL_DECODE_LZMA2,    /* Inno's: 1 byte, the dictionary's size, then LZMA2's stream */
} dxl_decode_kind;

typedef struct dxl_decoder dxl_decoder;

dxl_decoder *dxl_decoder_new(dxl_decode_kind kind);
void         dxl_decoder_free(dxl_decoder *d);

/* Decodes what *in holds (*in_len bytes) into out, out_size bytes at most:
 * *in and *in_len moved past what it took, *made what it wrote. 0 when more
 * may come, 1 once the stream has ended (its end marked: an LZMA stream
 * whose end is unmarked never says so), -1 when it is damaged, why in err.
 * A call that takes nothing and makes nothing wants more in. */
int dxl_decoder_run(dxl_decoder *d, const uint8_t **in, size_t *in_len, uint8_t *out, size_t out_size,
                    size_t *made, dxl_err *err);

#endif
