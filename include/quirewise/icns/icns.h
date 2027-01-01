/*
 * Quirewise ICNS: standalone Apple ICNS reader (PNG-chunk subset).
 *
 * First-party ISO C11 implementation extracted from quirewise-image
 * (src/formats/image/icns_codec.c). ICNS was present but UNWIRED in Image:
 * it was not registered in the image registry or dispatch table and no public
 * Image/SDK capability was claimed for it. This package is therefore a direct
 * probe/consumer verification artifact only; it does not make ICNS an Image or
 * Image SDK feature and does not invent support for chunk kinds the legacy
 * implementation did not decode.
 *
 * The legacy parser recognises only PNG payloads inside ICNS chunks:
 *   - file starts with "icns" and the big-endian declared size at offset 4
 *     equals the buffer size exactly;
 *   - chunks start at offset 8; each has a 4-byte type (ignored by the legacy
 *     parser), a big-endian u32 chunk size >= 8 that fits, and a payload of
 *     chunk_size - 8 bytes;
 *   - a chunk counts iff its payload begins with the 8-byte PNG signature AND
 *     qwpng_peek_dimensions() accepts it (valid IHDR/CRC at least);
 *   - at least one such chunk is required and the chunk walk must end exactly
 *     at the buffer size;
 *   - raw ARGB (icp4/icp5/...), JPEG 2000 (ic07/ic08/...), masks, TOC and all
 *     other chunks are skipped, not decoded.
 *
 * Read-only: no ICNS writer exists in the legacy code and none is added.
 *
 * Memory/error contract:
 *   - qwicns_decode_page*() return a malloc-owned pixel buffer in out_image;
 *     release with qwicns_image_release(). On failure out_image is zeroed and
 *     nothing is allocated.
 *   - NULL data/out -> INVALID_ARGUMENT; invalid container or index past the
 *     PNG chunk count -> FORMAT; PNG decode statuses (FORMAT, UNSUPPORTED,
 *     RESOURCE_LIMIT, OUT_OF_MEMORY, ...) propagate unchanged.
 *   - Output format is the decoded PNG format: GRAY8, RGB24 or RGBA32
 *     (straight alpha), passed through unchanged, exactly like the legacy
 *     Image path.
 *
 * ABI 1, version 0.10.0. Declarations and structure layouts are frozen for
 * the M8-B batch.
 */

#ifndef QUIREWISE_ICNS_ICNS_H
#define QUIREWISE_ICNS_ICNS_H

#include "quirewise/types/status.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
#  if defined(QW_ICNS_BUILD_SHARED)
#    if defined(QW_ICNS_EXPORTS)
#      define QW_ICNS_API __declspec(dllexport)
#    else
#      define QW_ICNS_API __declspec(dllimport)
#    endif
#  else
#    define QW_ICNS_API
#  endif
#elif defined(QW_ICNS_BUILD_SHARED)
#  define QW_ICNS_API __attribute__((visibility("default")))
#else
#  define QW_ICNS_API
#endif

#define QUIREWISE_ICNS_VERSION_MAJOR 0
#define QUIREWISE_ICNS_VERSION_MINOR 10
#define QUIREWISE_ICNS_VERSION_PATCH 0
#define QUIREWISE_ICNS_ABI_VERSION 1u

QW_ICNS_API uint32_t qwicns_abi_version(void);
QW_ICNS_API const char *qwicns_version_string(void);

/* Pixel layout of a decoded PNG chunk (same numeric values as the
 * corresponding Image / PNG pixel formats). */
typedef enum QwIcnsPixelFormat {
    QW_ICNS_PIXEL_GRAY8 = 1,
    QW_ICNS_PIXEL_RGB24 = 3,
    QW_ICNS_PIXEL_RGBA32 = 4
} QwIcnsPixelFormat;

/* A decoded ICNS PNG chunk. pixels is malloc-owned; stride and size follow
 * the source PNG (tightly packed: stride == width * channels). */
typedef struct QwIcnsImage {
    uint8_t *pixels;
    size_t size;
    size_t stride;
    uint32_t width;
    uint32_t height;
    QwIcnsPixelFormat format;
} QwIcnsImage;

/* PNG decode limits forwarded to qwpng_decode_ex(). These affect the decoded
 * PNG chunk only. Zero fields select the qwpng defaults (32768 per dimension,
 * 20,000,000 pixels, 80,000,000 decoded bytes); a zeroed structure is
 * equivalent to NULL (qwpng_decode defaults). struct_size must be 0 or
 * sizeof(QwIcnsDecodeOptions); flags must be 0. */
typedef struct QwIcnsDecodeOptions {
    uint32_t struct_size;
    uint32_t flags;
    uint32_t max_width;
    uint32_t max_height;
    size_t max_pixels;
    size_t max_decoded_bytes;
} QwIcnsDecodeOptions;

QW_ICNS_API void qwicns_decode_options_init(QwIcnsDecodeOptions *options);

/* Container recognition: returns 1 when data is a structurally valid "icns"
 * file (exact declared size, well-formed chunk walk, at least one PNG chunk
 * accepted by qwpng_peek_dimensions), 0 otherwise. Non-PNG chunks are skipped. */
QW_ICNS_API int qwicns_probe(const void *data, size_t size);

/* Count decodable PNG chunks. out_count NULL -> INVALID_ARGUMENT; *out_count
 * is zeroed first; invalid container -> FORMAT. */
QW_ICNS_API QwStatus qwicns_page_count(const uint8_t *data, size_t size,
                                       size_t *out_count);

/* Decode PNG chunk number page_index (0-based, in chunk order).
 *
 * NULL data or out_image -> INVALID_ARGUMENT; invalid container or
 * page_index >= count -> FORMAT; PNG statuses propagate. On success the
 * output is the PNG's GRAY8/RGB24/RGBA32 image, released with
 * qwicns_image_release(); on failure it is zeroed. */
QW_ICNS_API QwStatus qwicns_decode_page(const uint8_t *data, size_t size,
                                        size_t page_index,
                                        QwIcnsImage *out_image);
QW_ICNS_API QwStatus qwicns_decode_page_ex(const uint8_t *data, size_t size,
                                           size_t page_index,
                                           QwIcnsImage *out_image,
                                           const QwIcnsDecodeOptions *options);

/* Release a decoded image and zero the structure. NULL accepted. */
QW_ICNS_API void qwicns_image_release(QwIcnsImage *image);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_ICNS_ICNS_H */
