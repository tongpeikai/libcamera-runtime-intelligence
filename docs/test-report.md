# Test report

Environment: Windows source checkout with Python 3.x available. No Git metadata, Meson or Ninja was present in the checkout; native libcamera compilation is therefore **NOT VERIFIED** in this environment.

| Test | Result | Evidence |
|---|---:|---|
| Python unit tests | 4/4 passed | `python -m unittest discover -s tests -v` |
| Synthetic lifecycle stress | 10,000/10,000 rounds | 20,000 events; 1000 FPS model; 0 ms jitter; 0.5 ms P50/P95/P99 |
| Unsupported format boundary | verified by code path | raises `ValueError` |
| Real camera / V4L2 | NOT VERIFIED | no Linux device access in this shell |
| Media topology ioctl | NOT VERIFIED | `/dev/media*` unavailable in this shell |

The synthetic benchmark measures analyzer correctness and repeatability, not sensor throughput or kernel performance.
