/* core/decode.h: LZMA and LZMA2 as Inno Setup frames them, and zlib, each
 * stream handed over a byte at a time and in larger steps, and decoded into
 * an output smaller than it; damage refused. The streams were made by
 * Python's lzma and zlib from the four lines below, LZMA's 5 bytes of
 * properties and LZMA2's byte of its dictionary before them as Inno puts
 * them. */
#include "test.h"
#include "core/decode.h"

static const uint8_t payload[] = "Deus Ex: Game of the Year Edition\nDeus Ex: Game of the Year Edition\n"
                                 "Deus Ex: Game of the Year Edition\nDeus Ex: Game of the Year Edition\n";
static const uint8_t inno_lzma1[] = {
    0x5d, 0x00, 0x00, 0x01, 0x00, 0x00, 0x22, 0x19, 0x4a, 0xa7, 0x55, 0xdc, 0x57, 0x91, 0xf7, 0x74, 0xa6, 0x1f,
    0x7f, 0xed, 0xf6, 0xc2, 0x02, 0x86, 0x68, 0x17, 0x9e, 0xdc, 0x16, 0x29, 0xee, 0xd3, 0x4a, 0x5e, 0xb9, 0x8c,
    0xc3, 0x3b, 0xea, 0xf6, 0x43, 0x9a, 0xe6, 0xcd, 0x2a, 0x9f, 0x09, 0xff, 0xff, 0xf9, 0xb4, 0xe8, 0x00 };
static const uint8_t inno_lzma2[] = {
    0x08, 0xe0, 0x00, 0x87, 0x00, 0x2a, 0x5d, 0x00, 0x22, 0x19, 0x4a, 0xa7, 0x55, 0xdc, 0x57, 0x91, 0xf7, 0x74,
    0xa6, 0x1f, 0x7f, 0xed, 0xf6, 0xc2, 0x02, 0x86, 0x68, 0x17, 0x9e, 0xdc, 0x16, 0x29, 0xee, 0xd3, 0x4a, 0x5e,
    0xb9, 0x8c, 0xc3, 0x3b, 0xea, 0xf6, 0x43, 0x9a, 0xe6, 0xcd, 0x1d, 0x2c, 0x00, 0x00, 0x00 };
static const uint8_t zlib_stream[] = {
    0x78, 0xda, 0x73, 0x49, 0x2d, 0x2d, 0x56, 0x70, 0xad, 0xb0, 0x52, 0x70, 0x4f, 0xcc, 0x4d, 0x55, 0xc8, 0x4f,
    0x53, 0x28, 0xc9, 0x48, 0x55, 0x88, 0x4c, 0x4d, 0x2c, 0x52, 0x70, 0x4d, 0xc9, 0x2c, 0xc9, 0xcc, 0xcf, 0xe3,
    0x72, 0xa1, 0x8b, 0x0a, 0x00, 0x01, 0xdc, 0x2c, 0xfd };

/* All of in decoded, step bytes handed over at a time, into out (size
 * bytes): the bytes made, -1 when it is damaged; *ended once the stream
 * said it ended. */
static long decode_all(dxl_decode_kind kind, const uint8_t *in, size_t len, size_t step, uint8_t *out, size_t size,
                       int *ended) {
    dxl_decoder *d = dxl_decoder_new(kind);
    dxl_err e;
    size_t got = 0;
    *ended = 0;
    while (len && got < size) {
        size_t n = len < step ? len : step, made, left = n;
        const uint8_t *p = in;
        int r = dxl_decoder_run(d, &p, &left, out + got, size - got, &made, &e);
        got += made;
        in += n - left;
        len -= n - left;
        if (r < 0) {
            dxl_decoder_free(d);
            return -1;
        }
        if (r == 1) {
            *ended = 1;
            break;
        }
    }
    /* What it still holds, made once all is in. */
    for (int i = 0; i < 4 && got < size && !*ended; i++) {
        size_t made, none = 0;
        const uint8_t *p = in;
        if (dxl_decoder_run(d, &p, &none, out + got, size - got, &made, &e) == 1) *ended = 1;
        got += made;
    }
    dxl_decoder_free(d);
    return (long)got;
}

static void test_each_step(void) {
    const size_t want = sizeof payload - 1;
    uint8_t out[512];
    int ended;
    for (size_t step = 1; step <= 64; step = step == 1 ? 7 : step * 4) {
        CHECK_INT(decode_all(DXL_DECODE_LZMA1, inno_lzma1, sizeof inno_lzma1, step, out, sizeof out, &ended), want);
        CHECK(!memcmp(out, payload, want) && ended);
        CHECK_INT(decode_all(DXL_DECODE_LZMA2, inno_lzma2, sizeof inno_lzma2, step, out, sizeof out, &ended), want);
        CHECK(!memcmp(out, payload, want) && ended);
        CHECK_INT(decode_all(DXL_DECODE_ZLIB, zlib_stream, sizeof zlib_stream, step, out, sizeof out, &ended), want);
        CHECK(!memcmp(out, payload, want) && ended);
        CHECK_INT(decode_all(DXL_DECODE_STORED, payload, want, step, out, sizeof out, &ended), want);
        CHECK(!memcmp(out, payload, want));
    }
}

/* A zlib stream with a bit changed fails its check; LZMA2's dictionary
 * byte past 40 is none. */
static void test_damaged(void) {
    uint8_t bad[sizeof zlib_stream], out[512];
    int ended;
    memcpy(bad, zlib_stream, sizeof bad);
    bad[20] ^= 0x40;
    CHECK_INT(decode_all(DXL_DECODE_ZLIB, bad, sizeof bad, 64, out, sizeof out, &ended), -1);
    const uint8_t no_dictionary[] = { 41, 0x00 };
    CHECK_INT(decode_all(DXL_DECODE_LZMA2, no_dictionary, sizeof no_dictionary, 1, out, sizeof out, &ended), -1);
}

/* An output of 10 bytes: what fits, the rest on the calls after. */
static void test_small_output(void) {
    dxl_decoder *d = dxl_decoder_new(DXL_DECODE_LZMA1);
    const uint8_t *p = inno_lzma1;
    size_t left = sizeof inno_lzma1, made, total = 0;
    uint8_t small[10], all[200];
    dxl_err e;
    int r;
    do {
        r = dxl_decoder_run(d, &p, &left, small, sizeof small, &made, &e);
        memcpy(all + total, small, made);
        total += made;
    } while (r == 0 && (made || left));
    CHECK_INT(r, 1);
    CHECK_INT(total, sizeof payload - 1);
    CHECK(!memcmp(all, payload, sizeof payload - 1));
    dxl_decoder_free(d);
}

TEST_MAIN_BEGIN
    RUN(test_each_step);
    RUN(test_damaged);
    RUN(test_small_output);
TEST_MAIN_END
