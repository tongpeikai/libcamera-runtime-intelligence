"""Adapters for replaying libcamera/LTTng-like text or JSON trace records."""
import json, re
from .events import Event

_LINE = re.compile(r"(?P<ts>\d+(?:\.\d+)?)\s+(?P<name>[\w:.]+).*?(?:request|req)[=: ](?P<id>[\w-]+)", re.I)
_MAP = {'request_queued':'queued','request_submitted':'submitted','request_complete':'completed','request_processing':'processing','buffer_queued':'buffer_submitted','buffer_complete':'buffer_returned','request_cancelled':'cancelled','request_failed':'failed','frame_dropped':'dropped'}
def parse_trace(text):
    events=[]
    for line in text.splitlines():
        line=line.strip()
        if not line: continue
        try:
            row=json.loads(line); name=row.get('event',row.get('name','')); rid=str(row.get('request_id',row.get('request',''))); ts=row.get('timestamp_ns',int(float(row.get('timestamp',0))*1e9))
        except (ValueError, json.JSONDecodeError):
            m=_LINE.search(line)
            if not m: continue
            name=m.group('name').split(':')[-1]; rid=m.group('id'); ts=int(float(m.group('ts'))*1e9)
        kind=_MAP.get(name, name); events.append(Event(ts,kind,rid,stage=name,metadata={'source':'trace'}))
    return events
