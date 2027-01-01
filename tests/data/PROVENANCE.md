# Fixture provenance

ICNS had no fixture corpus in `quirewise-image` and the legacy implementation
was not wired into Image's registry or tests. This package therefore ships no
binary ICNS fixtures; `tests/icns_test.c` builds its own synthetic containers
at test time:

- PNG payloads are encoded deterministically with `quirewise-png`
  (`qwpng_encode_gray8`, `qwpng_encode_rgb8`, `qwpng_encode_rgba8`) from
  hand-written pixel arrays.
- ICNS containers are assembled byte by byte in the test (big-endian chunk
  sizes and declared size, `icns` magic, chunk types `ic07`/`ic11`/`icp4`/
  `TOC `/`AAAA`), including corrupted CRC, fake PNG payloads, non-PNG chunks,
  truncated/malformed containers.

No third-party imagery, no external tool output and no Image corpus data are
used. Because ICNS is unwired, direct probes plus the standalone C11/C++17
consumers are the only verification path (see evidence
`m8b-c1/a/B1b/REPORT.md`).
