# Usage

> ICNS is **not** an Image or Image SDK feature. This package is a direct
> standalone reader for the PNG-chunk subset the legacy Image file implemented
> without wiring. Do not advertise ICNS support from this package.

## Decode every PNG chunk

```c
#include "quirewise/icns/icns.h"

if (qwicns_probe(data, size)) {
    size_t count = 0;
    if (qwicns_page_count(data, size, &count) == QW_STATUS_OK) {
        for (size_t i = 0; i < count; ++i) {
            QwIcnsImage image;
            if (qwicns_decode_page(data, size, i, &image) == QW_STATUS_OK) {
                /* GRAY8, RGB24 or RGBA32 (straight alpha), straight from PNG */
                consume(image.pixels, image.width, image.height, image.format);
                qwicns_image_release(&image);
            }
        }
    }
}
```

`qwicns_probe` returns 1 only for an `icns` container whose declared size
equals the buffer length, whose chunk walk is exact, and which contains at
least one PNG chunk accepted by `qwpng_peek_dimensions`. Chunks whose type is
not PNG (raw ARGB, JPEG 2000, masks, TOC, ...) are skipped silently. The chunk
type is not inspected; a PNG payload under any 4-byte type counts.

## Budgets

```c
QwIcnsDecodeOptions options;
qwicns_decode_options_init(&options);
options.max_width = 512;
options.max_height = 512;
options.max_decoded_bytes = 1u << 20;
QwIcnsImage image;
QwStatus st = qwicns_decode_page_ex(data, size, 0, &image, &options);
```

Limits are forwarded to `qwpng_decode_ex`; zero fields use the PNG defaults
(32768 per dimension, 20,000,000 pixels, 80,000,000 decoded bytes).

## Errors

`QW_STATUS_ERR_INVALID_ARGUMENT` for NULL arguments or bad options;
`QW_STATUS_ERR_FORMAT` for an invalid container, an index past the PNG chunk
count, or PNG malformed-data errors; `QW_STATUS_ERR_UNSUPPORTED`,
`QW_STATUS_ERR_RESOURCE_LIMIT`, `QW_STATUS_ERR_OUT_OF_MEMORY` as propagated
from quirewise-png. Failure leaves the output zeroed and nothing allocated.
No cancellation is polled (the legacy ICNS reader had none).
