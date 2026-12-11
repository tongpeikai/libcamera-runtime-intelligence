# libcamera Runtime Intelligence

This repository contains a standalone engineering add-on for runtime observability and reliability validation around libcamera. It adds six practical capabilities without changing libcamera's public camera API: lifecycle event analysis, request timeout diagnosis, application-visible DMA-BUF ownership checks, media-device discovery, multi-camera memory/bandwidth budgeting, and repeatable stress execution.

## Quick validation

```bash
PYTHONPATH=. python3 -m unittest discover -s tests -v
PYTHONPATH=. python3 -m runtime_intelligence.stress --rounds 10000
PYTHONPATH=. python3 utils/runtime-intelligence.py events.json --timeout-ms 100
```

The included stress run is synthetic and deterministic. Real V4L2/media-controller/DMA-BUF hardware observations require Linux, device nodes, kernel ioctls and suitable permissions; unavailable hardware is reported as unverified or WARNING.

See [docs/runtime-intelligence.md](docs/runtime-intelligence.md), [docs/architecture.md](docs/architecture.md), and [CHANGELOG-runtime-intelligence.md](CHANGELOG-runtime-intelligence.md).
