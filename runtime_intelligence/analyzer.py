import json, statistics
from collections import defaultdict
from dataclasses import asdict

def _percentile(values, p):
    if not values: return None
    values = sorted(values); pos = (len(values)-1)*p/100; lo = int(pos); hi = min(lo+1, len(values)-1)
    return values[lo] + (values[hi]-values[lo])*(pos-lo)

def analyze_events(events):
    by_request = defaultdict(dict); frames = []
    for e in events:
        by_request[e.request_id][e.kind] = e
    for rid, x in by_request.items():
        if "submitted" in x and "completed" in x:
            latency = (x["completed"].timestamp_ns-x["submitted"].timestamp_ns)/1e6
            frames.append((x["submitted"].timestamp_ns, latency))
    frames.sort(); lat = [v for _, v in frames]; intervals = [(frames[i][0]-frames[i-1][0])/1e6 for i in range(1,len(frames))]
    fps = 1000/statistics.mean(intervals) if intervals and statistics.mean(intervals)>0 else 0
    return {"requests_completed": len(frames), "fps_estimate": fps, "latency_ms": {"p50": _percentile(lat,50), "p95": _percentile(lat,95), "p99": _percentile(lat,99), "max": max(lat) if lat else None}, "frame_interval_ms": {"mean": statistics.mean(intervals) if intervals else None, "jitter_stddev": statistics.pstdev(intervals) if len(intervals)>1 else None}, "events": len(events)}

def report(events):
    return json.dumps(analyze_events(events), indent=2)
