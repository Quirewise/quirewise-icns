# Security policy

## Supported versions

| Version | Supported |
|---|---|
| 0.10.x | yes |

## Scope

`quirewise-icns` parses untrusted ICNS byte buffers in process and delegates
PNG payloads to quirewise-png. It performs no I/O and runs no external
program. Container magic, exact declared size, chunk boundaries and PNG
dimension headers are validated before decoding; PNG payloads are bounded by
`QwIcnsDecodeOptions` (defaults: 32768 per dimension, 20,000,000 pixels,
80,000,000 decoded bytes). Failures return `QwStatus` with no partial output.

## Reporting a vulnerability

Report suspected memory-safety or denial-of-service issues privately to the
Quirewise maintainers. Include the input bytes (or generator), options and
build configuration.
