# Quirewise ICNS

Standalone reader for the **PNG-chunk subset of Apple ICNS** in ISO C11.
First-party implementation extracted from `quirewise-image`
(`src/formats/image/icns_codec.c`) under the Apache-2.0 license. No third-party
code is used.

## Status: direct-probe only, NOT an Image/SDK feature

ICNS was present in Image but **unwired**: it was not in the image registry or
dispatch table, no test corpus existed, and the published capability list said
"keep unwired". This package keeps that boundary: it is verified by direct
probes and a standalone consumer only, and it must not be reported as an Image
or Image SDK capability. Nothing here changes Image's dispatch.

## What it reads

The legacy parser recognises only PNG payloads inside ICNS chunks:

- File: starts with `icns`; big-endian declared size at offset 4 must equal the
  buffer size exactly; at least 16 bytes.
- Chunks from offset 8: 4-byte type (ignored), big-endian u32 size >= 8 that
  fits the remaining buffer; payload is `size - 8` bytes. The walk must end
  exactly at the buffer size.
- A chunk counts iff its payload begins with the 8-byte PNG signature and
  `qwpng_peek_dimensions()` accepts it (valid PNG header/CRC at minimum).
- `page_count` counts accepted PNG chunks; `decode_page(index)` decodes the
  index-th accepted PNG chunk with `qwpng_decode()` / `qwpng_decode_ex()` and
  returns the decoded PNG image as GRAY8, RGB24 or RGBA32 (straight alpha)
  without conversion.
- Everything else — raw ARGB `icp4`/`icp5`/..., JPEG 2000 (`ic07`/`ic08`/...),
  masks, `TOC `, unknown chunk types — is skipped, not decoded. A non-PNG chunk
  carrying a valid PNG payload is still counted and decoded because the legacy
  parser ignores the chunk type.

Read-only: Image had no ICNS writer and none is added. There is no ordering or
"best size" selection, no metadata beyond dimensions, no streaming/region API.

## API

```c
#include "quirewise/icns/icns.h"

uint32_t qwicns_abi_version(void);
const char *qwicns_version_string(void);

int      qwicns_probe(const void *data, size_t size);
QwStatus qwicns_page_count(const uint8_t *data, size_t size,
                           size_t *out_count);
QwStatus qwicns_decode_page(const uint8_t *data, size_t size,
                            size_t page_index, QwIcnsImage *out_image);
QwStatus qwicns_decode_page_ex(const uint8_t *data, size_t size,
                               size_t page_index, QwIcnsImage *out_image,
                               const QwIcnsDecodeOptions *options);
void     qwicns_decode_options_init(QwIcnsDecodeOptions *options);
void     qwicns_image_release(QwIcnsImage *image);
```

`QwIcnsImage`: `pixels` (malloc-owned on success), `size`, `stride`, `width`,
`height`, `format` (`QW_ICNS_PIXEL_GRAY8 = 1`, `QW_ICNS_PIXEL_RGB24 = 3`,
`QW_ICNS_PIXEL_RGBA32 = 4`). Release with `qwicns_image_release()`; on failure
the output is zeroed and nothing is allocated.

### Options

`QwIcnsDecodeOptions` (`struct_size` 0 or `sizeof`, `flags` must be 0):
`max_width`, `max_height`, `max_pixels`, `max_decoded_bytes` are forwarded to
`qwpng_decode_ex()`. Zero fields select the `qwpng` defaults (32768 per
dimension, 20,000,000 pixels, 80,000,000 decoded bytes); a zeroed options
structure is equivalent to NULL. Invalid `struct_size`/`flags` ->
`QW_STATUS_ERR_INVALID_ARGUMENT`.

### Errors

| Status | When |
|---|---|
| `QW_STATUS_OK` | success (probe: 1) |
| `QW_STATUS_ERR_INVALID_ARGUMENT` | NULL data/output, NULL `out_count`, bad options |
| `QW_STATUS_ERR_FORMAT` | invalid container (magic, exact declared size, chunk walk, zero PNG chunks, non-PNG chunks only), index >= PNG chunk count, or a PNG `FORMAT` error propagated from quirewise-png |
| `QW_STATUS_ERR_UNSUPPORTED` / `RESOURCE_LIMIT` / `OUT_OF_MEMORY` | propagated PNG statuses |
| `QW_STATUS_ERR_CANCELLED` | not produced (no cancellation in this package) |

`qwicns_probe` returns 1/0 and never decodes a PNG payload beyond
`qwpng_peek_dimensions` header validation.

## Dependencies

- `quirewise-types` (`Quirewise::Types`) — `QwStatus`.
- `quirewise-png` (`Quirewise::Png`) — `qwpng_peek_dimensions`,
  `qwpng_decode(_ex)`, `qwpng_image_release`; transitively `quirewise-deflate`.

The public header includes only `quirewise/types/status.h` and the C standard
library. No Image/SDK/PDF private header is included.

## Build and install

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DQUIREWISE_TYPES_SOURCE_DIR=/path/to/quirewise-types \
  -DQUIREWISE_PNG_SOURCE_DIR=/path/to/quirewise-png \
  -DQUIREWISE_DEFLATE_SOURCE_DIR=/path/to/quirewise-deflate
cmake --build build
ctest --test-dir build -R quirewise_icns --output-on-failure
cmake --install build --prefix /path/to/prefix
```

Installed dependencies can be used instead of `*_SOURCE_DIR` via
`CMAKE_PREFIX_PATH`. `-DQUIREWISE_ICNS_BUILD_SHARED=ON` builds the shared
variant (`libquirewise_icns.dll` + import lib on Windows). Installed layout:
`include/quirewise/icns/icns.h`, `lib/libquirewise_icns.a` (or shared library
and DLL), `lib/cmake/QuirewiseIcns/*`.

Downstream:

```cmake
find_package(QuirewiseIcns 0.10 CONFIG REQUIRED)
target_link_libraries(app PRIVATE Quirewise::Icns)
```

`examples/consumer.c` is an external C11 consumer that uses only the installed
package; the header is `extern "C"` guarded for C++17 consumers.

## Tests

`ctest -R quirewise_icns` runs `quirewise_icns_test` with synthetic fixtures
built in the test from `quirewise-png`-encoded payloads:

- single RGB24 chunk, exact declared size, GRAY8/RGB24/RGBA32 pass-through;
- multi-chunk skip behaviour (non-PNG chunks, ignored chunk types, index
  order);
- PNG payload with a corrupted IHDR CRC is not counted; a valid chunk after it
  is still page 0;
- fake PNG-signature payload not counted;
- malformed containers: wrong magic, short file, declared-size mismatch, chunk
  sizes < 8 / zero / extending past the buffer, trailing incomplete header,
  raw-only container;
- every truncation of a valid container fails with zeroed output;
- options (turn-down limits, bad struct_size/flags), NULL arguments and
  release semantics.

ICNS had no fixture corpus in Image; these synthetic containers and their
provenance are recorded in `tests/data/PROVENANCE.md`.

## Known limitations and intentional gaps (unwired status)

- PNG payloads only; ARGB/JPEG2000/mask/TOC chunks are ignored. This is the
  legacy implementation's coverage, not full ICNS.
- The chunk type is ignored; a 4-byte type such as `AAAA` with a PNG payload
  counts. This is the legacy parser's behaviour.
- No write path, no size/type selection, no metadata, no streaming.
- No Image registration or SDK capability; direct probes only.
- New repository is local only; no remote, release or CI run by A.

## Provenance and license

Extracted from `quirewise-image` commit
`3fc80a2418b4e5a4a2591a1056153390cd0dad4a` (`src/formats/image/icns_codec.c`).
PNG decoding from `quirewise-png` `7a82d9737ec37ebb27eb7990773ee4b77c71a79d`.
Mapping: [docs/migration-from-image.md](docs/migration-from-image.md).

Apache-2.0. See [LICENSE](LICENSE) and [SECURITY.md](SECURITY.md).
