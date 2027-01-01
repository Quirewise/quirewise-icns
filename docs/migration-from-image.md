# Migration from Image

Extracted from `quirewise-image`
`src/formats/image/icns_codec.c` (commit
`3fc80a2418b4e5a4a2591a1056153390cd0dad4a`). ICNS was **unwired** in Image:
not in `image_registry.c`, not reachable from `qwimage_decode_page`, no public
Image/SDK capability, no fixture corpus. The standalone package preserves that
status: only direct probes/consumers exercise it.

## Mapping

| Old symbol (icns_codec.c) | New location |
|---|---|
| `icns_parse` | `src/icns.c` `icns_parse` + `icns_chunk_is_png` |
| `qwimage_icns_probe` | `qwicns_probe` |
| `qwimage_icns_page_count` | `qwicns_page_count` |
| `qwimage_icns_decode_page` | `qwicns_decode_page(_ex)` |
| `qwimage_png_dimensions` in `icns_parse` | `qwpng_peek_dimensions` |
| `qwimage_decode_page` on the PNG payload | `qwpng_decode(_ex)` |

Output kind mapping: PNG GRAY8/RGB24/RGBA32 -> `QW_ICNS_PIXEL_GRAY8/RGB24/
RGBA32`, passed through unchanged (straight alpha), matching
`qwimage_decode_page`'s PNG dispatch.

## Preserved legacy behaviour

- Exact declared-size check (`be32(4) == size`), exact chunk walk to `size`,
  chunk size >= 8 that fits; at least one accepted PNG chunk.
- Chunk type is ignored; only the payload's PNG signature + valid PNG
  dimensions (checked by `qwpng_peek_dimensions`) decide whether a chunk
  counts.
- Non-PNG chunks are skipped (no ARGB, JPEG 2000, masks, TOC support).
- Index order is accepted-PNG-chunk order; index >= count -> `FORMAT`.
- `page_count` with NULL output -> `INVALID_ARGUMENT`; output zeroed first.
- Decode with NULL data/output -> `INVALID_ARGUMENT`; invalid container or bad
  index -> `FORMAT`; PNG errors propagate.

## Additions / normalisations

1. `QwIcnsDecodeOptions` forwards PNG decode limits (`qwpng_decode_ex`) for
   callers that need budgets; zero options equal the legacy defaults. The
   legacy function used `qwimage_decode_page` without a pushed budget, i.e.
   `qwpng_decode` defaults.
2. PNG decode statuses are returned directly instead of Image's internal
   `QwPageImage` mapping; the accepted/rejected set is the same.
3. No cancellation API (legacy had none), no streaming.
4. Still not registered in Image/SDK; the lead decides whether ICNS remains
   unwired (the plan says "ICNS 若未接入，直接探针验证并如实标注未接入").

## Not migrated here

- ICO/CUR -> `quirewise-ico`; BMP/DIB -> `quirewise-bmp`; GIF ->
  `quirewise-gif`.
- No ICNS writer existed in Image; none is added.
