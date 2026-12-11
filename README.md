# libcamera Runtime Intelligence

Linux camera runtime diagnostics and reliability framework featuring C++ event tracing, request lifecycle management, DMA-BUF resource tracking and performance analysis.

This project is built on top of the upstream [libcamera](https://libcamera.org/) source tree. Upstream source, copyright notices and licenses are retained. The `runtime_intelligence/`, `tests/`, `docs/`, and related utility files are the independent engineering contribution in this repository.

## Why this exists

Camera failures are often temporal rather than immediately visible: a request waits in a queue, a buffer is reused after ownership was lost, a media link is disabled, or a multi-camera configuration silently exceeds its memory budget. Runtime Intelligence provides small, composable diagnostics for those cases without changing libcamera's public camera API.

## Contributions

| Capability | Engineering problem | Implementation |
|---|---|---|
| Runtime Event Recorder | Correlating asynchronous camera activity | C++17 mutex-protected bounded ring buffer, monotonic timestamps, sequence IDs, overflow accounting and JSON Lines export |
| Request Lifecycle & Watchdog | Finding stuck, cancelled or invalid requests | C++ state machine with terminal-state guards and timeout queries, plus Python diagnostic reports |
| Pipeline Performance Analyzer | Separating completed, dropped, cancelled, failed and incomplete requests | C++/Python event correlation with explicit `FrameDropped`, P50/P95/P99, FPS, queue wait from queued-to-processing, interval and jitter statistics |
| DMA-BUF Lifecycle Guard | Detecting application-side ownership errors | C++ RAII FD wrapper, move semantics, registration/use/release validation; it does not infer physical memory from FD counts |
| Media Topology Doctor | Diagnosing Linux camera graph configuration | Real Linux `open`, `close`, `ioctl`, Media Controller `MEDIA_IOC_*` enumeration and enabled-link reporting |
| Multi-Camera Resource Budget Advisor | Catching memory and bandwidth overcommit | C++ NV12/YUYV/RGB24 layout-aware estimates and Python configuration/report tooling |

## Architecture

```text
libcamera callbacks / LTTng replay / V4L2 adapters
                         |
                 Runtime Event Recorder
                   /       |        \
                  /        |         \
       Request Lifecycle  Pipeline   DMA-BUF Guard
            + Watchdog   Analyzer          |
                  \        |              /
                   \       |             /
                    Reliability reports

 Media Topology Doctor ---> Media Controller / V4L2 diagnostics
 Resource Budget Advisor -> Memory and theoretical bandwidth checks
 Stress Runner ----------> Repeatable software-only lifecycle validation
```

## Build and test

The C++ modules are intentionally independently buildable. On Linux/WSL:

```bash
g++ -std=c++17 -Wall -Wextra -Werror \
  runtime_intelligence/event_recorder.cpp \
  runtime_intelligence/pipeline_analyzer.cpp \
  runtime_intelligence/dmabuf_guard.cpp \
  runtime_intelligence/resource_advisor.cpp \
  runtime_intelligence/request_lifecycle.cpp \
  runtime_intelligence/media_topology_backend.cpp \
  tests/cpp_core_smoke.cpp -o cpp-core-smoke
./cpp-core-smoke

g++ -std=c++17 -Wall -Wextra -Werror \
  runtime_intelligence/cpp/media_topology_doctor.cpp -o media-topology-doctor
./media-topology-doctor /dev/media0  # requires a real Media Controller device

PYTHONPATH=. python3 -m unittest discover -s tests -v
PYTHONPATH=. python3 -m runtime_intelligence.stress --rounds 100000
```

Sanitizer build:

```bash
g++ -std=c++17 -Wall -Wextra -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  runtime_intelligence/*.cpp tests/cpp_core_smoke.cpp -o cpp-core-sanitize
ASAN_OPTIONS=detect_leaks=1 ./cpp-core-sanitize
```

## Measured software results

The recorded deterministic stress run processed **100,000 rounds and 200,000 events**. It reported a 1,000 FPS synthetic model, 0.5 ms P50/P95/P99 request latency and 0 ms interval jitter. These are analyzer/stress measurements, not physical sensor throughput.

The v1.0.3 candidate software test run passed 9 Python tests, the C++ integration smoke test, the multithread recorder test, fixed-ring-buffer boundary tests, JSON Lines export, FD lifecycle checks, standalone Doctor compilation, and ASan/UBSan execution. See [docs/FINAL-TEST-REPORT.md](docs/FINAL-TEST-REPORT.md) for the complete matrix and classifications.

## Hardware scope and limitations

The topology doctor contains real Linux Media Controller ioctl code and reports device errors clearly. This release does not claim physical-camera, V4L2, Vivid, Media Controller hardware, LTTng capture, or kernel DMA-BUF memory verification. Those tests are explicitly marked NOT RUN or NOT VERIFIED in the report. Estimated memory and bandwidth values are labelled theoretical.

## Repository layout

```text
runtime_intelligence/       C++ core and Python analysis modules
runtime_intelligence/cpp/   Linux Media Controller doctor
tests/                      C++ smoke tests and Python tests
docs/                       Architecture, design, test and contribution evidence
utils/                      Command-line analysis utility
src/, include/, test/       Upstream libcamera source and tests
LICENSES/                   Upstream and third-party license texts
```

The v1.0.2 quality release validates odd-size NV12 layout, exact YUYV/RGB24 sizing, checked resource arithmetic, injectable topology enumeration, terminal request states and DMA-BUF statistics cleanup. The v1.0.3 candidate additionally preserves explicit timestamp zero, uses enum-backed request states, separates frame drops from failures and cancellations, and reports topology ioctl failures instead of returning a false PASS.

See [docs/runtime-intelligence.md](docs/runtime-intelligence.md), [docs/architecture.md](docs/architecture.md), [docs/FINAL-TEST-REPORT.md](docs/FINAL-TEST-REPORT.md), [docs/WORKLOAD-CONTRIBUTION-EVIDENCE.md](docs/WORKLOAD-CONTRIBUTION-EVIDENCE.md), [docs/HARDWARE-VALIDATION-GUIDE.md](docs/HARDWARE-VALIDATION-GUIDE.md), and [CHANGELOG-runtime-intelligence.md](CHANGELOG-runtime-intelligence.md).
