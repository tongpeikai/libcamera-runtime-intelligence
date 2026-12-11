"""Layout-aware, checked resource estimates matching the C++ advisor."""
from dataclasses import dataclass, asdict
import math

@dataclass
class CameraConfig:
    name: str
    width: int
    height: int
    pixel_format: str
    fps: float
    buffers: int

FORMATS = {"NV12", "YUYV", "RGB24", "RGB", "MJPEG"}
_MAX = (1 << 64) - 1

def _checked_mul(left, right):
    value = left * right
    if value > _MAX:
        raise OverflowError("resource estimate overflow")
    return value

def _aligned(value, alignment):
    if value > _MAX - alignment + 1:
        raise OverflowError("stride overflow")
    return ((value + alignment - 1) // alignment) * alignment

def _layout(config, alignment):
    if (not isinstance(config.width, int) or not isinstance(config.height, int)
            or not isinstance(config.buffers, int) or config.width <= 0
            or config.height <= 0 or config.buffers <= 0 or alignment <= 0):
        raise ValueError("invalid camera dimensions, buffers, or alignment")
    if config.pixel_format not in FORMATS:
        raise ValueError(f"unsupported pixel format: {config.pixel_format}")
    if not math.isfinite(config.fps) or config.fps < 0:
        raise ValueError("fps must be finite and non-negative")
    if config.pixel_format == "MJPEG":
        return None, None
    bytes_per_pixel = {"NV12": 1, "YUYV": 2, "RGB24": 3, "RGB": 3}[config.pixel_format]
    stride = _aligned(_checked_mul(config.width, bytes_per_pixel), alignment)
    rows = config.height + ((config.height + 1) // 2 if config.pixel_format == "NV12" else 0)
    return stride, _checked_mul(stride, rows)

def advise(configs, memory_budget=0, bandwidth_budget=0, alignment=1):
    if memory_budget < 0 or bandwidth_budget < 0 or alignment <= 0:
        raise ValueError("budgets and alignment must be non-negative/positive")
    rows = []
    for config in configs:
        stride, frame_bytes = _layout(config, alignment)
        memory = _checked_mul(frame_bytes, config.buffers) if frame_bytes is not None else None
        throughput = None if frame_bytes is None else frame_bytes * config.fps
        if throughput is not None and throughput > _MAX:
            raise OverflowError("bandwidth estimate overflow")
        rows.append({**asdict(config), "stride_bytes": stride, "frame_bytes": frame_bytes,
                     "memory_bytes": memory, "throughput_bytes_s": throughput, "estimate": True})
    memory = sum(row["memory_bytes"] or 0 for row in rows)
    bandwidth = sum(row["throughput_bytes_s"] or 0 for row in rows)
    if memory > _MAX or bandwidth > _MAX:
        raise OverflowError("aggregate estimate overflow")
    return {"cameras": rows, "total_memory_bytes": memory, "total_bandwidth_bytes_s": bandwidth,
            "memory_budget_bytes": memory_budget, "bandwidth_budget_bytes_s": bandwidth_budget,
            "memory_over_budget": bool(memory_budget and memory > memory_budget),
            "bandwidth_over_budget": bool(bandwidth_budget and bandwidth > bandwidth_budget)}
