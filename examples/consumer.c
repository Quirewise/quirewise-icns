/* Minimal external consumer of the installed quirewise-icns package.
 *
 * Builds with only the installed public header and CMake package:
 *   find_package(QuirewiseIcns 0.10 CONFIG REQUIRED)
 *   target_link_libraries(qwicns_consumer PRIVATE Quirewise::Icns)
 *
 * Usage: qwicns_consumer <input.icns>
 *
 * Reports container recognition and decodes every PNG chunk. ICNS is unwired
 * in Image; this is a direct consumer of the standalone package only. */

#include "quirewise/icns/icns.h"

#include <stdio.h>
#include <stdlib.h>

static unsigned char *load_file(const char *path, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    long length;
    unsigned char *data;
    if (file == NULL) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    data = (unsigned char *)malloc((size_t)length);
    if (data == NULL) {
        fclose(file);
        return NULL;
    }
    if (fread(data, 1u, (size_t)length, file) != (size_t)length) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)length;
    return data;
}

int main(int argc, char **argv)
{
    unsigned char *data;
    size_t size = 0u;
    size_t count = 0u;

    if (argc != 2) {
        fprintf(stderr, "usage: qwicns_consumer <input.icns>\n");
        return 2;
    }
    printf("quirewise-icns %s (abi %u) - direct probe only, not an Image/SDK "
           "capability\n",
           qwicns_version_string(), (unsigned)qwicns_abi_version());
    data = load_file(argv[1], &size);
    if (data == NULL) {
        fprintf(stderr, "cannot read %s\n", argv[1]);
        return 1;
    }
    printf("probe: %d\n", qwicns_probe(data, size));
    if (qwicns_page_count(data, size, &count) != QW_STATUS_OK) {
        fprintf(stderr, "not a PNG-chunk ICNS container\n");
        free(data);
        return 1;
    }
    printf("PNG chunks: %zu\n", count);
    for (size_t i = 0u; i < count; ++i) {
        QwIcnsImage image;
        QwStatus status = qwicns_decode_page(data, size, i, &image);
        if (status != QW_STATUS_OK) {
            fprintf(stderr, "chunk %zu decode failed: %d\n", i, (int)status);
            continue;
        }
        printf("  [%zu] %ux%u %s %zu bytes\n", i, image.width, image.height,
               image.format == QW_ICNS_PIXEL_GRAY8 ? "GRAY8"
               : image.format == QW_ICNS_PIXEL_RGB24 ? "RGB24"
                                                    : "RGBA32",
               image.size);
        qwicns_image_release(&image);
    }
    free(data);
    return 0;
}
