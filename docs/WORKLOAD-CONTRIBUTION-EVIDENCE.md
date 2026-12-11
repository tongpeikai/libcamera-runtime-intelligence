# WORKLOAD & CONTRIBUTION EVIDENCE

This report records only independent work in the current source snapshot and excludes upstream libcamera files, generated caches and build outputs.

## Implemented files

| Area | Files | Evidence of implementation |
|---|---|---|
| Event/analyzer | `runtime_intelligence/events.py`, `analyzer.py` | Thread-safe event log, CSV/JSON export, latency percentiles, FPS and jitter |
| Watchdog | `runtime_intelligence/watchdog.py` | Timeout findings with request id, age and last stage |
| DMA-BUF guard | `runtime_intelligence/dmabuf_guard.py` | Ownership transitions, double-release/unknown-buffer errors, live report |
| Resource advisor | `runtime_intelligence/resource_advisor.py` | NV12/YUYV/RGB sizing, alignment, pool memory and theoretical bandwidth |
| Media topology C++ | `runtime_intelligence/cpp/media_topology_doctor.cpp`, `media_topology_backend.*` | `MEDIA_IOC_DEVICE_INFO`, `MEDIA_IOC_ENUM_ENTITIES`, `MEDIA_IOC_ENUM_LINKS`, enabled-link flags, injectable enumeration |
| Request lifecycle C++ | `request_lifecycle.hpp/.cpp` | Mutex-protected submit/progress/complete/outstanding tracking |
| Trace integration | `runtime_intelligence/trace_adapter.py` | JSON-lines and LTTng-like text replay into common events |
| Stress | `runtime_intelligence/stress.py` | Deterministic repeated lifecycle generation |

## Counts and test evidence

* v1.0.3 candidate changes the independent C++/Python/test/CI paths in addition to the existing core; the independent C++ core is counted from tracked `runtime_intelligence/*.hpp` and `*.cpp` files, excluding upstream `src/`, `include/` and generated files. Reproducible commands: `git ls-files 'runtime_intelligence/*.hpp' 'runtime_intelligence/*.cpp' | ForEach-Object { (Get-Content $_).Count } | Measure-Object -Sum` on PowerShell, or `git ls-files 'runtime_intelligence/*.hpp' 'runtime_intelligence/*.cpp' | xargs wc -l` on Linux.
* 9 Python unit tests passed in the latest run.
* 1 C++ RequestLifecycle smoke test passed.
* C++ Media Topology Doctor compiled with `g++ -std=c++17 -Wall -Wextra -Werror`.
* RequestLifecycle compiled with the same warning policy.
* Synthetic stress: 100,000 rounds, 200,000 events, 0.5 ms P50/P95/P99, 1,000 FPS model, 0 ms jitter.
* v1.0.2 specifically verified fixed-ring capacity 0/2, DMA-BUF active-use rejection, odd-height NV12, YUYV/RGB24 exact sizing, invalid floating-point inputs, last-stage timeout reporting and terminal request constraints.
* v1.0.3 candidate specifically verified explicit zero timestamps, frame-drop/failure/cancellation separation, queued-to-processing queue wait, enum-backed terminal states, and Doctor non-PASS error reporting.
* Invalid pixel format boundary raised `ValueError`.
* Missing `/dev/media999` returned structured `WARNING` and `No such file or directory`.

## Status classification

* **COMPLETED:** standalone event analysis, watchdog logic, DMA-BUF ownership guard, resource advisor, C++ media ioctl tool, C++ request lifecycle core, trace replay, deterministic tests.
* **PARTIALLY COMPLETED:** direct libcamera callback/tracepoint wiring; adapters and replay are implemented, but no invasive upstream core changes were made.
* **NOT VERIFIED:** full libcamera Meson build, real LTTng capture, real V4L2 format enumeration, Vivid, physical camera, kernel DMA-BUF memory accounting. Meson remains unavailable in the WSL environment and no `/dev/media*` device is exposed.
* **SKIPPED:** automatic hardware restart and physical-memory inference, because they would be unsafe or technically unsupported from userspace evidence alone.

The complete software test matrix and command evidence are recorded in [FINAL-TEST-REPORT.md](FINAL-TEST-REPORT.md).
