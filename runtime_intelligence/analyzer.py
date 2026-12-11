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
        if not e.request_id: continue
        if e.kind == 'submitted':
            by_request[e.request_id] = {'submitted': e}
        elif e.kind == 'queued' and 'submitted' not in by_request[e.request_id]:
            by_request[e.request_id] = {'submitted': e, 'queued': e}
        elif e.kind == 'queued':
            by_request[e.request_id]['queued'] = e
        elif e.kind in ('cancelled', 'failed', 'dropped'):
            by_request[e.request_id][e.kind] = e
        elif e.kind not in by_request[e.request_id]:
            by_request[e.request_id][e.kind] = e
    for rid, x in by_request.items():
        if "submitted" in x and "completed" in x:
            if x["completed"].timestamp_ns >= x["submitted"].timestamp_ns and 'cancelled' not in x and 'failed' not in x and 'dropped' not in x:
                latency = (x["completed"].timestamp_ns-x["submitted"].timestamp_ns)/1e6
                queued = x.get('queued'); processing = x.get('processing')
                wait = ((processing.timestamp_ns - queued.timestamp_ns) / 1e6
                        if queued and processing and processing.timestamp_ns >= queued.timestamp_ns else None)
                frames.append((x["submitted"].timestamp_ns, latency, wait))
    frames.sort(); lat = [row[1] for row in frames]; intervals = [(frames[i][0]-frames[i-1][0])/1e6 for i in range(1,len(frames))]
    waits = [row[2] for row in frames if row[2] is not None]
    fps = 1000/statistics.mean(intervals) if intervals and statistics.mean(intervals)>0 else 0
    return {"requests_completed": len(frames), "frame_drops": sum(1 for x in by_request.values() if 'dropped' in x),
            "failed": sum(1 for x in by_request.values() if 'failed' in x),
            "cancelled": sum(1 for x in by_request.values() if 'cancelled' in x), "fps_estimate": fps,
            "queue_wait_ms": {"mean": statistics.mean(waits) if waits else None},
            "latency_ms": {"p50": _percentile(lat,50), "p95": _percentile(lat,95), "p99": _percentile(lat,99), "max": max(lat) if lat else None}, "frame_interval_ms": {"mean": statistics.mean(intervals) if intervals else None, "jitter_stddev": statistics.pstdev(intervals) if len(intervals)>1 else None}, "events": len(events)}

def report(events):
    return json.dumps(analyze_events(events), indent=2)
