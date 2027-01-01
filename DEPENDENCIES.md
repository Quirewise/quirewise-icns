# Dependencies

`quirewise-icns` is a first-party C11 implementation with no third-party
source, generated table or binary. Chunk parsing lives here; PNG payloads are
decoded by `quirewise-png`.

## Direct dependencies

| Package | Target | Version | Pinned commit | License | Used for |
|---|---|---|---|---|---|
| `quirewise-types` | `Quirewise::Types` | 0.2.0 | `1fd6726668754c5a03e19951185e716d090515b3` | Apache-2.0 | `QwStatus` in the public header |
| `quirewise-png` | `Quirewise::Png` | 0.10.0 | `7a82d9737ec37ebb27eb7990773ee4b77c71a79d` | Apache-2.0 | `qwpng_peek_dimensions`, `qwpng_decode(_ex)`, `qwpng_image_release` |

`quirewise-png` itself requires `quirewise-deflate`; the installed
`QuirewiseIcnsConfig.cmake` calls `find_dependency` for Types and Png (Png
resolves Deflate). The public header includes only `quirewise/types/status.h`
and the C standard library.

## Reverse dependencies

None. ICNS is unwired in Image and no consumer links this package in the M8-B
candidate; `quirewise-image` does not depend on `quirewise-icns`. The
dependency direction is strictly consumer -> codec if a consumer is added
later.

## Build

`QUIREWISE_PNG_SOURCE_DIR` (+ `QUIREWISE_DEFLATE_SOURCE_DIR` for its
dependency) and `QUIREWISE_TYPES_SOURCE_DIR` select in-tree checkouts;
otherwise installed packages are resolved from `CMAKE_PREFIX_PATH`.
