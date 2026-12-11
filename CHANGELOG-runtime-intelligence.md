# Runtime Intelligence changelog

## v1.0.2

Quality release: replaced the deque-backed recorder with a fixed-capacity ring buffer, added DMA-BUF active-use accounting and release protection, aligned Python resource estimates with C++ layouts, corrected watchdog and pipeline terminal-event handling, and expanded exception-path tests and CI coverage.

## v1.0.1

Quality release: corrected YUYV/RGB24 and odd-height NV12 layout calculations, added checked arithmetic and finite-input validation, added injectable Media Controller entity enumeration with mock coverage, hardened timestamp/state handling, improved JSON escaping, synchronized DMA-BUF statistics, and refreshed release documentation.

## v1.0.0

Added a standalone runtime intelligence package with lifecycle events, percentile/jitter analysis, timeout diagnosis, DMA-BUF ownership checks, media-device discovery, multi-camera resource budgeting, deterministic stress execution, unit tests and architecture documentation.
