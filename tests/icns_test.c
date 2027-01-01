/* quirewise-icns tests: exact-size container parsing, chunk walk, PNG-only
 * recognition, multi-chunk indices, GRAY8/RGB24/RGBA32 pass-through, options
 * and malformed/truncated inputs. Synthetic ICNS containers are built here
 * from PNG payloads encoded with quirewise-png. */

#include "quirewise/icns/icns.h"
#include "quirewise/png/png.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int checks;

static void check(int condition, const char *what, int line)
{
    checks++;
    if (!condition) {
        failures++;
        fprintf(stderr, "FAIL line %d: %s\n", line, what);
    }
}

#define CHECK(cond, what) check((cond) != 0, (what), __LINE__)

static void be32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}

static size_t icns_begin(uint8_t *out)
{
    memcpy(out, "icns", 4u);
    be32(out + 4u, 0u);
    return 8u;
}

static size_t icns_add(uint8_t *out, size_t pos, const char type[4],
                       const uint8_t *payload, size_t payload_size)
{
    memcpy(out + pos, type, 4u);
    be32(out + pos + 4u, (uint32_t)(payload_size + 8u));
    memcpy(out + pos + 8u, payload, payload_size);
    return pos + 8u + payload_size;
}

static size_t icns_end(uint8_t *out, size_t pos)
{
    be32(out + 4u, (uint32_t)pos);
    return pos;
}

static size_t encode_rgba_into(const uint8_t *rgba, uint32_t w, uint32_t h,
                               uint8_t *out, size_t capacity);

static void test_single_and_pass_through(void)
{
    uint8_t png[4096];
    uint8_t icns[8192];
    uint8_t rgb[6] = {10u, 20u, 30u, 40u, 50u, 60u};
    uint8_t rgba[16] = {1u, 2u, 3u, 255u, 4u, 5u, 6u, 128u,
                        7u, 8u, 9u, 0u, 10u, 11u, 12u, 200u};
    uint8_t gray[4] = {12u, 34u, 56u, 78u};
    size_t png_size = 0u;
    size_t pos, total;
    size_t count = 0u;
    QwIcnsImage image;
    QwIcnsDecodeOptions options;

    /* RGB24 single-chunk. */
    CHECK(qwpng_encode_rgb8(rgb, 2u, 1u, png, sizeof(png), &png_size) ==
              QW_STATUS_OK,
          "encode rgb png");
    pos = icns_begin(icns);
    pos = icns_add(icns, pos, "ic07", png, png_size);
    total = icns_end(icns, pos);
    CHECK(qwicns_probe(icns, total) == 1, "single probe");
    CHECK(qwicns_probe(icns, total - 1u) == 0, "declared size mismatch");
    CHECK(qwicns_page_count(icns, total, &count) == QW_STATUS_OK &&
              count == 1u,
          "single count");
    memset(&image, 0, sizeof(image));
    CHECK(qwicns_decode_page(icns, total, 0u, &image) == QW_STATUS_OK,
          "single decode");
    CHECK(image.width == 2u && image.height == 1u &&
              image.format == QW_ICNS_PIXEL_RGB24 && image.size == 6u &&
              image.stride == 6u,
          "single RGB24 shape");
    CHECK(memcmp(image.pixels, rgb, 6u) == 0, "single RGB24 pixels");
    qwicns_image_release(&image);
    CHECK(image.pixels == NULL && image.size == 0u, "release resets");
    memset(&image, 0, sizeof(image));
    CHECK(qwicns_decode_page(icns, total, 1u, &image) ==
              QW_STATUS_ERR_FORMAT && image.pixels == NULL,
          "index past count");
    memset(&image, 0, sizeof(image));
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, NULL) ==
              QW_STATUS_OK,
          "decode_ex NULL options");
    qwicns_image_release(&image);

    /* Multi-chunk: non-PNG chunks are skipped; a non-standard type holding a
     * valid PNG still counts (legacy ignores the chunk type). */
    {
        uint8_t raw[5] = {9u, 8u, 7u, 6u, 5u};
        uint8_t toc[8] = {0u, 0u, 0u, 8u, 0u, 0u, 0u, 0u};
        uint8_t gray1[1] = {77u};
        size_t rgba_size = 0u, gray_size = 0u, one_size = 0u;
        uint8_t png_rgba[4096], png_gray[4096], png_one[4096];
        CHECK(qwpng_encode_rgba8(rgba, 2u, 2u, png_rgba, sizeof(png_rgba),
                                 &rgba_size) == QW_STATUS_OK,
              "encode rgba png");
        CHECK(qwpng_encode_gray8(gray1, 1u, 1u, png_gray, sizeof(png_gray),
                                 &gray_size) == QW_STATUS_OK,
              "encode gray1 png");
        CHECK(qwpng_encode_rgb8(rgb, 2u, 1u, png_one, sizeof(png_one),
                                &one_size) == QW_STATUS_OK,
              "encode rgb again");
        pos = icns_begin(icns);
        pos = icns_add(icns, pos, "icp4", raw, sizeof(raw));
        pos = icns_add(icns, pos, "ic07", png_rgba, rgba_size);
        pos = icns_add(icns, pos, "TOC ", toc, sizeof(toc));
        pos = icns_add(icns, pos, "ic11", png_gray, gray_size);
        pos = icns_add(icns, pos, "AAAA", png_one, one_size);
        total = icns_end(icns, pos);
        CHECK(qwicns_probe(icns, total) == 1, "multi probe");
        CHECK(qwicns_page_count(icns, total, &count) == QW_STATUS_OK &&
                  count == 3u,
              "multi count skips non-PNG chunks");
        memset(&image, 0, sizeof(image));
        CHECK(qwicns_decode_page(icns, total, 0u, &image) == QW_STATUS_OK,
              "multi page 0 RGBA decode");
        CHECK(image.width == 2u && image.height == 2u &&
                  image.format == QW_ICNS_PIXEL_RGBA32 && image.size == 16u &&
                  image.stride == 8u,
              "RGBA32 pass-through shape");
        CHECK(memcmp(image.pixels, rgba, 16u) == 0,
              "RGBA32 straight alpha pass-through");
        qwicns_image_release(&image);
        memset(&image, 0, sizeof(image));
        CHECK(qwicns_decode_page(icns, total, 1u, &image) == QW_STATUS_OK,
              "multi page 1 GRAY8 decode");
        CHECK(image.format == QW_ICNS_PIXEL_GRAY8 && image.width == 1u &&
                  image.height == 1u && image.size == 1u &&
                  image.pixels[0] == 77u,
              "GRAY8 pass-through");
        qwicns_image_release(&image);
        memset(&image, 0, sizeof(image));
        CHECK(qwicns_decode_page(icns, total, 2u, &image) == QW_STATUS_OK,
              "multi page 2 (unknown chunk type) decode");
        CHECK(image.format == QW_ICNS_PIXEL_RGB24 &&
                  memcmp(image.pixels, rgb, 6u) == 0,
              "chunk type ignored for PNG payload");
        qwicns_image_release(&image);
    }

    /* PNG payload with a corrupted IHDR CRC is not counted. */
    {
        uint8_t corrupt[4096];
        size_t corrupt_size = png_size;
        memcpy(corrupt, png, png_size);
        corrupt[29] ^= 0xFFu;
        pos = icns_begin(icns);
        pos = icns_add(icns, pos, "ic07", corrupt, corrupt_size);
        total = icns_end(icns, pos);
        CHECK(qwicns_probe(icns, total) == 0,
              "corrupt PNG payload not counted");
        CHECK(qwicns_page_count(icns, total, &count) ==
                  QW_STATUS_ERR_FORMAT && count == 0u,
              "corrupt PNG container count fails");
        memset(&image, 0, sizeof(image));
        CHECK(qwicns_decode_page(icns, total, 0u, &image) ==
                  QW_STATUS_ERR_FORMAT && image.pixels == NULL,
              "corrupt PNG container decode fails");
        /* Add a valid chunk after the corrupt one: only the valid one counts. */
        pos = icns_begin(icns);
        pos = icns_add(icns, pos, "ic07", corrupt, corrupt_size);
        pos = icns_add(icns, pos, "ic07", png, png_size);
        total = icns_end(icns, pos);
        CHECK(qwicns_probe(icns, total) == 1, "valid chunk after corrupt");
        CHECK(qwicns_page_count(icns, total, &count) == QW_STATUS_OK &&
                  count == 1u,
              "corrupt chunk skipped in count");
        memset(&image, 0, sizeof(image));
        CHECK(qwicns_decode_page(icns, total, 0u, &image) == QW_STATUS_OK &&
                  image.format == QW_ICNS_PIXEL_RGB24,
              "page 0 is the valid chunk");
        qwicns_image_release(&image);
    }

    /* PNG-signature payload that is not a decodable PNG -> not counted. */
    {
        uint8_t fake[16] = {137u, 80u, 78u, 71u, 13u, 10u, 26u, 10u,
                            0u, 0u, 0u, 13u, 'I', 'H', 'D', 'R'};
        pos = icns_begin(icns);
        pos = icns_add(icns, pos, "ic07", fake, sizeof(fake));
        total = icns_end(icns, pos);
        CHECK(qwicns_probe(icns, total) == 0,
              "fake PNG payload not counted");
    }

    /* Options. */
    qwicns_decode_options_init(&options);
    CHECK(options.struct_size == sizeof(options) && options.flags == 0u &&
              options.max_width == 0u,
          "options init");
    /* Use the RGBA 2x2 image. */
    png_size = encode_rgba_into(rgba, 2u, 2u, png, sizeof(png));
    CHECK(png_size > 0u, "encode rgba into png");
    pos = icns_begin(icns);
    pos = icns_add(icns, pos, "ic07", png, png_size);
    total = icns_end(icns, pos);
    memset(&image, 0, sizeof(image));
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, &options) ==
              QW_STATUS_OK,
          "zeroed options decode");
    qwicns_image_release(&image);
    options.max_width = 1u;
    memset(&image, 0, sizeof(image));
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, &options) ==
              QW_STATUS_ERR_RESOURCE_LIMIT && image.pixels == NULL,
          "max_width tightens PNG");
    qwicns_decode_options_init(&options);
    options.max_height = 1u;
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, &options) ==
              QW_STATUS_ERR_RESOURCE_LIMIT,
          "max_height tightens PNG");
    qwicns_decode_options_init(&options);
    options.max_pixels = 3u;
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, &options) ==
              QW_STATUS_ERR_RESOURCE_LIMIT,
          "max_pixels tightens PNG");
    qwicns_decode_options_init(&options);
    options.max_decoded_bytes = 8u;
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, &options) ==
              QW_STATUS_ERR_RESOURCE_LIMIT,
          "max_decoded_bytes tightens PNG");
    options.max_decoded_bytes = 16u;
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, &options) ==
              QW_STATUS_OK,
          "exact max_decoded_bytes accepted");
    qwicns_image_release(&image);
    qwicns_decode_options_init(&options);
    options.struct_size = 2u;
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, &options) ==
              QW_STATUS_ERR_INVALID_ARGUMENT,
          "bad options struct_size");
    qwicns_decode_options_init(&options);
    options.flags = 1u;
    CHECK(qwicns_decode_page_ex(icns, total, 0u, &image, &options) ==
              QW_STATUS_ERR_INVALID_ARGUMENT,
          "bad options flags");
}

/* Helper: encode RGBA into a fresh buffer and return its size. */
static size_t encode_rgba_into(const uint8_t *rgba, uint32_t w, uint32_t h,
                               uint8_t *out, size_t capacity)
{
    size_t size = 0u;
    if (qwpng_encode_rgba8(rgba, w, h, out, capacity, &size) != QW_STATUS_OK) {
        return 0u;
    }
    return size;
}

static void test_malformed(void)
{
    uint8_t png[4096];
    uint8_t icns[8192];
    uint8_t rgb[6] = {10u, 20u, 30u, 40u, 50u, 60u};
    size_t png_size = 0u;
    size_t pos, total, cut;
    QwIcnsImage image;
    size_t count = 7u;

    CHECK(qwpng_encode_rgb8(rgb, 2u, 1u, png, sizeof(png), &png_size) ==
              QW_STATUS_OK,
          "encode rgb png");
    pos = icns_begin(icns);
    pos = icns_add(icns, pos, "ic07", png, png_size);
    total = icns_end(icns, pos);

    CHECK(qwicns_probe(NULL, total) == 0, "probe NULL");
    CHECK(qwicns_probe(icns, 0u) == 0, "probe zero size");
    CHECK(qwicns_probe(icns, 15u) == 0, "probe short");
    {
        uint8_t copy[8192];
        /* wrong magic */
        memcpy(copy, icns, total);
        copy[0] = 'x';
        CHECK(qwicns_probe(copy, total) == 0, "wrong magic");
        /* chunk size < 8 */
        memcpy(copy, icns, total);
        be32(copy + 12u, 4u);
        CHECK(qwicns_probe(copy, total) == 0, "chunk size < 8");
        /* chunk size zero */
        be32(copy + 12u, 0u);
        CHECK(qwicns_probe(copy, total) == 0, "chunk size zero");
        /* chunk extends past buffer */
        memcpy(copy, icns, total);
        be32(copy + 12u, (uint32_t)(total));
        CHECK(qwicns_probe(copy, total) == 0, "chunk past buffer");
        /* trailing incomplete chunk header */
        memcpy(copy, icns, total);
        copy[total] = 'x';
        copy[total + 1u] = 'y';
        copy[total + 2u] = 'z';
        copy[total + 3u] = 'w';
        be32(copy + 4u, (uint32_t)(total + 4u));
        CHECK(qwicns_probe(copy, total + 4u) == 0,
              "trailing incomplete chunk header");
        /* empty (payload-less) chunk appended after the valid PNG chunk:
         * still a valid container with one PNG chunk. */
        memcpy(copy, icns, total);
        memcpy(copy + total, "TOC ", 4u);
        be32(copy + total + 4u, 8u);
        be32(copy + 4u, (uint32_t)(total + 8u));
        CHECK(qwicns_probe(copy, total + 8u) == 1,
              "empty chunk appended keeps valid PNG");
        /* An empty chunk alone is not a valid container. */
        {
            uint8_t none[1] = {0u};
            size_t p = icns_begin(copy);
            p = icns_add(copy, p, "TOC ", none, 0u);
            p = icns_end(copy, p);
            CHECK(qwicns_probe(copy, p) == 0,
                  "payload-less chunk only rejected");
        }
        /* No PNG chunk at all: payload of non-PNG chunks only. */
        {
            uint8_t raw[3] = {1u, 2u, 3u};
            size_t p = icns_begin(copy);
            p = icns_add(copy, p, "icp4", raw, sizeof(raw));
            p = icns_add(copy, p, "TOC ", raw, sizeof(raw));
            p = icns_end(copy, p);
            CHECK(qwicns_probe(copy, p) == 0, "raw-only container rejected");
            CHECK(qwicns_page_count(copy, p, &count) ==
                      QW_STATUS_ERR_FORMAT && count == 0u,
                  "raw-only count fails");
            memset(&image, 0, sizeof(image));
            CHECK(qwicns_decode_page(copy, p, 0u, &image) ==
                      QW_STATUS_ERR_FORMAT && image.pixels == NULL,
                  "raw-only decode fails");
        }
    }

    /* Every truncation fails the exact declared size and leaves no output. */
    for (cut = 1u; cut < total; ++cut) {
        CHECK(qwicns_probe(icns, cut) == 0, "truncated probe");
        memset(&image, 0xAA, sizeof(image));
        CHECK(qwicns_decode_page(icns, cut, 0u, &image) != QW_STATUS_OK,
              "truncated decode fails");
        CHECK(image.pixels == NULL && image.size == 0u,
              "truncated decode leaves zeroed image");
    }
    /* Extra trailing byte fails the declared size. */
    {
        uint8_t copy[8192];
        memcpy(copy, icns, total);
        copy[total] = 0u;
        CHECK(qwicns_probe(copy, total + 1u) == 0, "trailing byte rejected");
    }

    /* Argument handling. */
    CHECK(qwicns_page_count(icns, total, NULL) ==
              QW_STATUS_ERR_INVALID_ARGUMENT,
          "page_count NULL out");
    CHECK(qwicns_page_count(NULL, total, &count) == QW_STATUS_ERR_FORMAT &&
              count == 0u,
          "page_count NULL data");
    CHECK(qwicns_decode_page(NULL, total, 0u, &image) ==
              QW_STATUS_ERR_INVALID_ARGUMENT,
          "decode NULL data");
    CHECK(qwicns_decode_page(icns, total, 0u, NULL) ==
              QW_STATUS_ERR_INVALID_ARGUMENT,
          "decode NULL out");
    qwicns_image_release(NULL);
    {
        QwIcnsImage zero;
        memset(&zero, 0, sizeof(zero));
        qwicns_image_release(&zero);
        CHECK(zero.pixels == NULL, "release zeroed");
    }
}

int main(void)
{
    test_single_and_pass_through();
    test_malformed();
    if (failures != 0) {
        fprintf(stderr, "icns_test: %d of %d checks failed\n", failures,
                checks);
        return 1;
    }
    printf("icns_test: %d checks passed\n", checks);
    return 0;
}
