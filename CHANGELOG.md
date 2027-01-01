# Changelog

## [0.10.0] - 2026-01-01

### Added

- First standalone release of the PNG-chunk ICNS reader extracted from
  `quirewise-image` (`src/formats/image/icns_codec.c`, commit
  `3fc80a2418b4e5a4a2591a1056153390cd0dad4a`):
  - exact declared-size container check and chunk walk;
  - PNG-payload recognition (PNG signature + valid PNG dimensions) with all
    other chunk kinds skipped;
  - GRAY8/RGB24/RGBA32 pass-through via `quirewise-png`;
  - optional PNG decode limits (`QwIcnsDecodeOptions`);
  - static and shared CMake packages (`Quirewise::Icns`, `QuirewiseIcns`),
    install rules, external C11 consumer, tests and documentation.

### Notes

- Direct-probe only. ICNS was unwired in Image and remains unwired; this
  package is not an Image/Image SDK capability.
- Read-only; no writer.
- ABI 1; version 0.10.0.
