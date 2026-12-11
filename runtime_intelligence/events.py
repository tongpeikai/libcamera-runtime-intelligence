from dataclasses import dataclass, asdict
import csv, json, time
from pathlib import Path
from threading import Lock

@dataclass(frozen=True)
class Event:
    timestamp_ns: int
    kind: str
    request_id: str = ""
    buffer_id: str = ""
    stage: str = ""
    status: str = ""
    metadata: dict | None = None

class EventLog:
    def __init__(self):
        self._events, self._lock = [], Lock()
    def record(self, kind, request_id="", buffer_id="", stage="", status="", metadata=None, timestamp_ns=None):
        event = Event(time.monotonic_ns() if timestamp_ns is None else timestamp_ns, kind, request_id, buffer_id, stage, status, metadata or {})
        with self._lock: self._events.append(event)
        return event
    def snapshot(self):
        with self._lock: return list(self._events)
    def dump_json(self, path):
        Path(path).write_text(json.dumps([asdict(e) for e in self.snapshot()], indent=2), encoding="utf-8")
    def dump_csv(self, path):
        rows = [asdict(e) for e in self.snapshot()]
        with Path(path).open("w", newline="", encoding="utf-8") as f:
            w = csv.DictWriter(f, fieldnames=rows[0].keys() if rows else list(Event.__dataclass_fields__))
            w.writeheader(); w.writerows(rows)
