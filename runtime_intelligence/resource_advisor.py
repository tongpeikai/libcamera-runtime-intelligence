from dataclasses import dataclass, asdict

@dataclass
class CameraConfig:
    name: str; width: int; height: int; pixel_format: str; fps: float; buffers: int

FORMATS = {"NV12": 1.5, "YUYV": 2.0, "RGB24": 3.0, "RGB": 3.0, "MJPEG": None}

def advise(configs, memory_budget=0, bandwidth_budget=0, alignment=1):
    rows=[]
    for c in configs:
        if c.pixel_format not in FORMATS: raise ValueError(f"unsupported pixel format: {c.pixel_format}")
        bpp=FORMATS[c.pixel_format]; stride=((c.width* (2 if c.pixel_format=='YUYV' else 3 if bpp==3 else 1)+alignment-1)//alignment)*alignment
        frame_bytes = int(stride*c.height*(1.5 if c.pixel_format=='NV12' else 1 if c.pixel_format=='YUYV' or bpp==3 else 1)) if bpp is not None else None
        rows.append({**asdict(c), "stride_bytes":stride, "frame_bytes":frame_bytes, "memory_bytes":frame_bytes*c.buffers if frame_bytes else None, "throughput_bytes_s":frame_bytes*c.fps if frame_bytes else None, "estimate":True})
    memory=sum(x["memory_bytes"] or 0 for x in rows); bandwidth=sum(x["throughput_bytes_s"] or 0 for x in rows)
    return {"cameras":rows,"total_memory_bytes":memory,"total_bandwidth_bytes_s":bandwidth,"memory_budget_bytes":memory_budget,"bandwidth_budget_bytes_s":bandwidth_budget,"memory_over_budget":bool(memory_budget and memory>memory_budget),"bandwidth_over_budget":bool(bandwidth_budget and bandwidth>bandwidth_budget)}
