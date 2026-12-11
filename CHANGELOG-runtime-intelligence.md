# Runtime Intelligence changelog

## v1.0.3 candidate

- Added explicit `FrameDropped`, `RequestFailed` and `RequestProcessing` event semantics.
- Separated completed, dropped, cancelled, failed and incomplete request counts.
- Corrected queue-wait measurement to use queued-to-processing time.
- Made zero a valid explicit event timestamp by distinguishing it from an omitted timestamp.
- Converted RequestLifecycle diagnostics to use `RequestState` internally with monotonic transition guards.
- Added FD validity checks with `fcntl(F_GETFD)` and made topology ioctl failures visible in Doctor output.

## v1.0.2

Quality release: replaced the deque-backed recorder with a fixed-capacity ring buffer, added DMA-BUF active-use accounting and release protection, aligned Python resource estimates with C++ layouts, corrected watchdog and pipeline terminal-event handling, and expanded exception-path tests and CI coverage.

## v1.0.1

Quality release: corrected YUYV/RGB24 and odd-height NV12 layout calculations, added checked arithmetic and finite-input validation, added injectable Media Controller entity enumeration with mock coverage, hardened timestamp/state handling, improved JSON escaping, synchronized DMA-BUF statistics, and refreshed release documentation.

## v1.0.0

Added a standalone runtime intelligence package with lifecycle events, percentile/jitter analysis, timeout diagnosis, DMA-BUF ownership checks, media-device discovery, multi-camera resource budgeting, deterministic stress execution, unit tests and architecture documentation.
