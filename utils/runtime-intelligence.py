#!/usr/bin/env python3
import argparse, json, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parents[1]))
from runtime_intelligence.events import Event, EventLog
from runtime_intelligence.analyzer import analyze_events
from runtime_intelligence.watchdog import find_timeouts
def main():
    p=argparse.ArgumentParser(description='Analyze libcamera runtime event JSON')
    p.add_argument('input'); p.add_argument('--timeout-ms',type=float); p.add_argument('--csv'); p.add_argument('--report')
    a=p.parse_args(); rows=json.loads(Path(a.input).read_text()); events=[Event(**r) for r in rows]; result=analyze_events(events)
    if a.timeout_ms is not None: result['watchdog']=find_timeouts(events,a.timeout_ms)
    text=json.dumps(result,indent=2); print(text)
    if a.report: Path(a.report).write_text(text)
    if a.csv:
        log = EventLog()
        for event in events:
            log.record(event.kind, event.request_id, event.buffer_id, event.stage, event.status, event.metadata, event.timestamp_ns)
        log.dump_csv(a.csv)
if __name__=='__main__': main()
