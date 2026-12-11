# Architecture

```text
libcamera callbacks / tracepoints / V4L2 adapters
                    |
              EventLog (JSON/CSV)
        _________/ | \____________
       /           |              \
 analyzer      watchdog       DMA-BUF guard
       \           |              /
        performance + reliability report

 media topology doctor ---> hardware diagnosis
 resource advisor -------> memory/bandwidth budget
 stress runner -----------> repeatable lifecycle validation
```
