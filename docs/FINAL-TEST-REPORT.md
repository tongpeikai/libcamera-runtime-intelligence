# Final Test Report

Date: 2026-12-11 (Asia/Shanghai), release candidate v1.0.3

## Environment

Tests ran in WSL2 Ubuntu 24.04. Compiler: `g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`. Python: `3.13.15`. The source checkout has Ninja and g++, but Meson was not installed; therefore the complete upstream Meson build was not run.

## Results

| Area | Status | Actual evidence |
|---|---|---|
| C++ core independent build | PASS | Seven C++ implementation sources plus smoke test compiled with C++17, `-Wall -Wextra -Werror` |
| Media topology doctor compile | PASS | Linux `media.h`/`ioctl` implementation compiled with strict warnings |
| Python unit tests | PASS | 9 passed, 0 failed |
| Pixel-format exact layout tests | PASS | NV12 odd height, YUYV and RGB24 stride/frame/pool calculations |
| Resource input validation | PASS | NaN FPS and checked arithmetic paths |
| ioctl mock topology test | PASS | Injected entity backend, normal EINVAL termination and duplicate protection |
| C++ module integration smoke | PASS | Event recorder + lifecycle + analyzer + DMA-BUF RAII + advisor executable passed |
| Multithread test | PASS | 4 threads × 1,000 event records; 4,000 retained, 0 lost |
| Request state machine | PASS | Duplicate submit, progress, complete, repeated complete, cleanup assertions passed |
| Ring buffer boundary | PASS | Fixed array ring capacity 0 and 2; retained order and counted evictions |
| JSON Lines export | PASS | C++ recorder output contained structured sequence records |
| JSON/trace compatibility | PASS | JSON event export reload and text trace replay passed |
| DMA-BUF FD lifecycle | PASS | `/dev/null` owned FD registered, active-use release rejected, ended use released and closed |
| Invalid input | PASS | Invalid resource budget raises `ValueError`/`invalid_argument` paths |
| Sanitizers | PASS | ASan + UBSan executable ran with leak detection enabled |
| Large synthetic stress | PASS | 100,000 rounds, 200,000 events, 1,000 FPS model, 0.5 ms P50/P95/P99, 0 ms jitter |
| Standalone Doctor CI build | PASS | `media_topology_doctor.cpp` compiled with strict warnings; device execution remains conditional |
| Explicit timestamp zero | PASS | C++ recorder accepts explicit zero without substituting a clock value |
| Pipeline outcome separation | PASS | C++ smoke covers completed, dropped, cancelled, failed and incomplete outcomes |
| Queue wait definition | PASS | C++ smoke measures queued-to-processing time |
| Real camera/V4L2/media/DMA-BUF hardware | NOT RUN | Explicitly excluded from this round |
| Full upstream Meson build | NOT SUPPORTED | Meson unavailable in current WSL environment |

## Module coverage

* Media Topology Doctor: real Linux `open`, `close`, `ioctl`, `MEDIA_IOC_DEVICE_INFO`, `MEDIA_IOC_ENUM_ENTITIES`, and `MEDIA_IOC_ENUM_LINKS` code is present. Entity enumeration also has an injectable backend with mock termination and duplicate protection tests.
* RequestLifecycle: submit, progress, complete, cancel, fail, timeout query and finished-record cleanup are covered by C++ smoke assertions.
* EventRecorder: fixed-capacity array ring, monotonic timestamp, sequence number, overflow counter, mutex protection, snapshot order and JSON Lines export are covered.
* Pipeline analyzer: request correlation, explicit drop/failure/cancellation outcomes, duration percentiles, frame interval, FPS, jitter and queued-to-processing wait are implemented and exercised.
* DMA-BUF guard: owned FD move semantics and safe close behavior are exercised; physical DMA-BUF memory is intentionally not inferred.
* Resource advisor: NV12/YUYV/RGB24 stride, alignment, pool bytes, bandwidth and invalid configuration paths are exercised.

## Problems found and fixed

1. Strict compilation caught misleading-indentation in the recorder; control flow was split into explicit statements.
2. Strict compilation caught Linux `media_links_enum` pointer/count misuse; iteration now uses the entity-reported pad/link counts.
3. Earlier Python timestamp handling incorrectly treated timestamp zero as missing; it now checks `None` explicitly.
4. Request lifecycle previously allowed duplicate submission and terminal-state mutation; explicit state guards now reject those transitions.
5. C++ event recorder initially had no export surface; JSON Lines export was added and tested.
6. v1.0.1 corrected YUYV/RGB24 double multiplication, odd-height NV12 sizing, finite-FPS validation and checked arithmetic.
7. v1.0.1 added injectable topology enumeration and fixed zero-timestamp, duplicate-event, terminal-state and DMA-BUF statistics edge cases.
8. v1.0.2 replaced the deque-backed recorder, added DMA-BUF active-use protection, unified Python layout arithmetic, fixed watchdog last-stage reporting, and separated cancelled/failed/incomplete pipeline requests.
9. v1.0.3 candidate added explicit frame-drop events, enum-backed lifecycle state, explicit zero timestamps, queued-to-processing wait semantics, FD validity checks, and non-PASS topology error reporting.

## Final conclusion

Software-only validation of the new C++ core passed. Hardware-dependent behavior is deliberately classified as NOT RUN/NOT VERIFIED, and the full upstream build is NOT SUPPORTED until Meson is available. No test result is presented as real-device validation.
