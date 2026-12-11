# Runtime Intelligence

This add-on provides six independently testable capabilities around libcamera:

* `events.py` is a thread-safe lifecycle event log with JSON/CSV export.
* `analyzer.py` derives completion count, FPS estimate, latency P50/P95/P99 and jitter.
* `watchdog.py` detects requests still incomplete at a configured age and reports the last stage.
* `dmabuf_guard.py` validates application-visible ownership transitions and explicitly does not claim physical memory measurements.
* `media_topology.py` enumerates `/dev/media*`; absent hardware is WARNING, not FAIL.
* `resource_advisor.py` computes aligned frame memory, buffer pool memory and theoretical throughput for NV12/YUYV/RGB.
* `stress.py` runs deterministic lifecycle stress rounds for CI and algorithm validation.

The event schema is deliberately compatible with trace adapters: producers can map libcamera request callbacks or tracepoint records to `submitted`, `queued`, `buffer_submitted`, `buffer_returned`, `completed`, and `cancelled` events without changing the analysis layer.

## Examples

```bash
python3 -m unittest discover -s tests -v
python3 -m runtime_intelligence.stress --rounds 10000
python3 utils/runtime-intelligence.py events.json --timeout-ms 100 --report report.json
```

Physical camera, V4L2 ioctl, DMA-BUF kernel accounting and real sensor throughput require Linux devices and permissions. Synthetic tests are labelled as such; they are not hardware benchmarks.
