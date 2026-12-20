#include "core/decode.h"

#include "Lzma2Dec.h"
#include "LzmaDec.h"
#include <zlib.h>

#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct dxl_decoder {
    dxl_decode_kind kind;
    int             ready;       /* LZMA's properties read and its decoder made; at once for the others */
    int             ended;
    uint8_t         props[5];
    size_t          nprops;
    CLzmaDec        lzma;
    CLzma2Dec       lzma2;
    z_stream        z;
};

static void *sz_alloc(ISzAllocPtr p, size_t size) { (void)p; return malloc(size); }
static void  sz_free(ISzAllocPtr p, void *a) { (void)p; free(a); }
static const ISzAlloc sz = { sz_alloc, sz_free };

dxl_decoder *dxl_decoder_new(dxl_decode_kind kind) {
    dxl_decoder *d = dxl_xmalloc(sizeof *d);
    memset(d, 0, sizeof *d);
    d->kind = kind;
    LzmaDec_Construct(&d->lzma);
    Lzma2Dec_Construct(&d->lzma2);
    if (kind == DXL_DECODE_ZLIB && inflateInit2(&d->z, 15 + 32) != Z_OK) {
        free(d);
        return NULL;
    }
    d->ready = kind == DXL_DECODE_STORED || kind == DXL_DECODE_ZLIB;
    return d;
}

void dxl_decoder_free(dxl_decoder *d) {
    if (!d) return;
    if (d->kind == DXL_DECODE_ZLIB) inflateEnd(&d->z);
    LzmaDec_Free(&d->lzma, &sz);
    Lzma2Dec_Free(&d->lzma2, &sz);
    free(d);
}

/* LZMA's properties, 5 bytes, or LZMA2's 1, before its stream: its decoder
 * made once they are all in. -1 when they are bad. */
static int props(dxl_decoder *d, const uint8_t **in, size_t *in_len, dxl_err *err) {
    size_t want = d->kind == DXL_DECODE_LZMA1 ? 5 : 1;
    while (!d->ready && *in_len) {
        d->props[d->nprops++] = *(*in)++;
        (*in_len)--;
        if (d->nprops < want) continue;
        SRes r = d->kind == DXL_DECODE_LZMA1 ? LzmaDec_Allocate(&d->lzma, d->props, 5, &sz)
                                             : Lzma2Dec_Allocate(&d->lzma2, d->props[0], &sz);
        if (r != SZ_OK) {
            dxl_err_set(err, r == SZ_ERROR_MEM ? "no memory for the LZMA dictionary" : "the LZMA properties are bad");
            return -1;
        }
        if (d->kind == DXL_DECODE_LZMA1) LzmaDec_Init(&d->lzma);
        else Lzma2Dec_Init(&d->lzma2);
        d->ready = 1;
    }
    return 0;
}

int dxl_decoder_run(dxl_decoder *d, const uint8_t **in, size_t *in_len, uint8_t *out, size_t out_size,
                    size_t *made, dxl_err *err) {
    *made = 0;
    if (d->ended) return 1;
    if (!d->ready && props(d, in, in_len, err) != 0) return -1;
    if (!d->ready) return 0;
    if (d->kind == DXL_DECODE_STORED) {
        size_t n = *in_len < out_size ? *in_len : out_size;
        memcpy(out, *in, n);
        *in += n;
        *in_len -= n;
        *made = n;
        return 0;
    }
    if (d->kind == DXL_DECODE_ZLIB) {
        d->z.next_in = (Bytef *)*in;
        d->z.avail_in = (uInt)(*in_len < UINT_MAX ? *in_len : UINT_MAX);
        d->z.next_out = out;
        d->z.avail_out = (uInt)(out_size < UINT_MAX ? out_size : UINT_MAX);
        int r = inflate(&d->z, Z_NO_FLUSH);
        size_t took = (size_t)(d->z.next_in - (Bytef *)*in);
        *in += took;
        *in_len -= took;
        *made = (size_t)(d->z.next_out - out);
        if (r == Z_STREAM_END) return d->ended = 1;
        if (r == Z_OK || r == Z_BUF_ERROR) return 0;
        dxl_err_set(err, "the zlib stream is damaged (%s)", d->z.msg ? d->z.msg : "no reason given");
        return -1;
    }
    SizeT dl = out_size, sl = *in_len;
    ELzmaStatus st;
    SRes r = d->kind == DXL_DECODE_LZMA1 ? LzmaDec_DecodeToBuf(&d->lzma, out, &dl, *in, &sl, LZMA_FINISH_ANY, &st)
                                         : Lzma2Dec_DecodeToBuf(&d->lzma2, out, &dl, *in, &sl, LZMA_FINISH_ANY, &st);
    *in += sl;
    *in_len -= sl;
    *made = dl;
    if (r != SZ_OK) {
        dxl_err_set(err, "the LZMA stream is damaged");
        return -1;
    }
    if (st == LZMA_STATUS_FINISHED_WITH_MARK) return d->ended = 1;
    return 0;
}
