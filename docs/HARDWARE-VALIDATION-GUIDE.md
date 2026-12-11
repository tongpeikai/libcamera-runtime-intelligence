# Hardware Validation Guide

This is a future execution guide, not a record of tests already run. Use it only on a Linux host with an actual camera stack and suitable permissions.

## Device and topology inventory

```bash
ls -l /dev/media* /dev/video* /dev/v4l-subdev* 2>/dev/null
v4l2-ctl --list-devices
media-ctl --print-topology
runtime_intelligence/cpp/media_topology_doctor /dev/media0
```

Record the kernel, libcamera commit, driver, sensor, permissions and device nodes. Compare Media Controller entity/pad/link output with the Doctor JSON, including enabled-link flags.

## V4L2 and request validation

For each video node collect `v4l2-ctl --all` and `--list-formats-ext`, then run the intended resolution, format and buffer count. Capture request submit, queue, buffer and completion events. Replay JSON Lines or LTTng-like text with `runtime_intelligence.trace_adapter` and compare request IDs, queue wait, duration, cancellation and incomplete-request counts.

## DMA-BUF and continuous capture

Record application-visible FD ownership transitions and inspect `/proc/<pid>/fd` before and after capture. Verify normal shutdown, allocator failure, cancellation and start/stop loops close every owned FD. Physical memory must be measured with kernel/allocator telemetry; the guard does not infer it from FD counts.

Run at least 60 seconds for each supported resolution, format and buffer count. Record FPS, P50/P95/P99 latency, frame interval, jitter, drops and resource cleanup. Use identical baseline/instrumented configurations.

## Fault injection and evidence

Exercise missing nodes, permission denial, disabled links, ioctl errors, request cancellation, stream stop with outstanding work and allocator failure. Expect structured diagnostics, bounded shutdown and no FD leak. Store raw JSON/CSV, commands, environment and pass/fail criteria. Label results `REAL_DEVICE_VERIFIED`, `MOCK_VERIFIED` or `NOT VERIFIED`; synthetic results are never sensor throughput.
