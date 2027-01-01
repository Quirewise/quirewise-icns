/* ICNS PNG-chunk reader: port of quirewise-image
 * src/formats/image/icns_codec.c. Container/chunk parsing lives here; PNG
 * payloads are decoded by the public quirewise-png API. */

#include "quirewise/icns/icns.h"

#include "quirewise/png/png.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t icns_png_signature[8] = {137u, 80u, 78u, 71u,
                                              13u, 10u, 26u, 10u};

static uint32_t icns_read_u32_be(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) |
           ((uint32_t)data[2] << 8) | (uint32_t)data[3];
}

static int icns_chunk_is_png(const uint8_t *bytes, size_t offset,
                             size_t chunk_size)
{
    size_t payload_size = chunk_size - 8u;
    uint32_t width = 0u;
    uint32_t height = 0u;

    if (payload_size < sizeof(icns_png_signature) ||
        memcmp(bytes + offset + 8u, icns_png_signature,
               sizeof(icns_png_signature)) != 0) {
        return 0;
    }
    /* The legacy parser counts a chunk only when PNG dimensions parse. */
    return qwpng_peek_dimensions(bytes + offset + 8u, payload_size, &width,
                                 &height) == QW_STATUS_OK;
}

/* Legacy icns_parse(): returns 1 when the container is exactly framed, the
 * chunk walk ends at size and at least one PNG chunk is counted. */
static int icns_parse(const uint8_t *bytes, size_t size, size_t *out_count)
{
    size_t offset = 8u;
    size_t count = 0u;
    uint32_t declared_size;

    if (bytes == NULL || size < 16u || memcmp(bytes, "icns", 4u) != 0) {
        return 0;
    }
    declared_size = icns_read_u32_be(bytes + 4u);
    if ((size_t)declared_size != size) return 0;
    while (offset < size) {
        uint32_t chunk_size;
        if (size - offset < 8u) return 0;
        chunk_size = icns_read_u32_be(bytes + offset + 4u);
        if (chunk_size < 8u || (size_t)chunk_size > size - offset) return 0;
        if (icns_chunk_is_png(bytes, offset, (size_t)chunk_size)) {
            ++count;
        }
        offset += (size_t)chunk_size;
    }
    if (offset != size || count == 0u) return 0;
    if (out_count != NULL) *out_count = count;
    return 1;
}

uint32_t qwicns_abi_version(void)
{
    return QUIREWISE_ICNS_ABI_VERSION;
}

const char *qwicns_version_string(void)
{
    return "0.10.0";
}

void qwicns_decode_options_init(QwIcnsDecodeOptions *options)
{
    if (options == NULL) return;
    memset(options, 0, sizeof(*options));
    options->struct_size = (uint32_t)sizeof(*options);
}

static QwStatus icns_png_limits(const QwIcnsDecodeOptions *options,
                                QwPngDecodeLimits *limits, int *use_limits)
{
    int any;

    *use_limits = 0;
    if (options == NULL) return QW_STATUS_OK;
    if (options->struct_size != 0u &&
        options->struct_size != (uint32_t)sizeof(*options)) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    if (options->flags != 0u) return QW_STATUS_ERR_INVALID_ARGUMENT;
    any = options->max_width != 0u || options->max_height != 0u ||
          options->max_pixels != 0u || options->max_decoded_bytes != 0u;
    if (!any) return QW_STATUS_OK;
    qwpng_decode_limits_init(limits);
    limits->max_width = options->max_width;
    limits->max_height = options->max_height;
    limits->max_pixels = options->max_pixels;
    limits->max_decoded_bytes = options->max_decoded_bytes;
    limits->max_inflated_bytes = 0u;
    *use_limits = 1;
    return QW_STATUS_OK;
}

int qwicns_probe(const void *data, size_t size)
{
    return icns_parse((const uint8_t *)data, size, NULL);
}

QwStatus qwicns_page_count(const uint8_t *data, size_t size,
                           size_t *out_count)
{
    if (out_count == NULL) return QW_STATUS_ERR_INVALID_ARGUMENT;
    *out_count = 0u;
    if (!icns_parse(data, size, out_count)) return QW_STATUS_ERR_FORMAT;
    return QW_STATUS_OK;
}

QwStatus qwicns_decode_page(const uint8_t *data, size_t size,
                            size_t page_index, QwIcnsImage *out_image)
{
    return qwicns_decode_page_ex(data, size, page_index, out_image, NULL);
}

QwStatus qwicns_decode_page_ex(const uint8_t *data, size_t size,
                               size_t page_index, QwIcnsImage *out_image,
                               const QwIcnsDecodeOptions *options)
{
    size_t offset = 8u;
    size_t current = 0u;
    size_t count = 0u;
    QwPngDecodeLimits limits;
    int use_limits = 0;
    QwStatus status;

    if (out_image != NULL) memset(out_image, 0, sizeof(*out_image));
    if (data == NULL || out_image == NULL) {
        return QW_STATUS_ERR_INVALID_ARGUMENT;
    }
    status = icns_png_limits(options, &limits, &use_limits);
    if (status != QW_STATUS_OK) return status;
    if (!icns_parse(data, size, &count) || page_index >= count) {
        return QW_STATUS_ERR_FORMAT;
    }
    while (offset < size) {
        uint32_t chunk_size = icns_read_u32_be(data + offset + 4u);
        if (icns_chunk_is_png(data, offset, (size_t)chunk_size)) {
            if (current == page_index) {
                QwPngImage decoded;
                memset(&decoded, 0, sizeof(decoded));
                status = use_limits
                    ? qwpng_decode_ex(data + offset + 8u,
                                      (size_t)chunk_size - 8u, &decoded,
                                      &limits)
                    : qwpng_decode(data + offset + 8u,
                                   (size_t)chunk_size - 8u, &decoded);
                if (status != QW_STATUS_OK) return status;
                switch (decoded.format) {
                case QW_PNG_PIXEL_GRAY8:
                    out_image->format = QW_ICNS_PIXEL_GRAY8;
                    break;
                case QW_PNG_PIXEL_RGB24:
                    out_image->format = QW_ICNS_PIXEL_RGB24;
                    break;
                case QW_PNG_PIXEL_RGBA32:
                    out_image->format = QW_ICNS_PIXEL_RGBA32;
                    break;
                default:
                    qwpng_image_release(&decoded);
                    return QW_STATUS_ERR_FORMAT;
                }
                out_image->pixels = decoded.pixels;
                out_image->size = decoded.size;
                out_image->stride = decoded.stride;
                out_image->width = decoded.width;
                out_image->height = decoded.height;
                decoded.pixels = NULL;
                qwpng_image_release(&decoded);
                return QW_STATUS_OK;
            }
            ++current;
        }
        offset += (size_t)chunk_size;
    }
    return QW_STATUS_ERR_FORMAT;
}

void qwicns_image_release(QwIcnsImage *image)
{
    if (image == NULL) return;
    free(image->pixels);
    memset(image, 0, sizeof(*image));
}
