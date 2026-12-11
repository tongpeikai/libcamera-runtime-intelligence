from collections import defaultdict
from threading import Lock
class DmaBufGuard:
    """Tracks ownership transitions; it never infers physical memory from an fd."""
    def __init__(self): self._live={}; self._uses=defaultdict(int); self._lock=Lock()
    def allocate(self, buffer_id, fd=None):
        with self._lock:
            if buffer_id in self._live: raise RuntimeError(f"duplicate allocation: {buffer_id}")
            self._live[buffer_id]={"fd":fd,"state":"allocated"}; self._uses[buffer_id]+=1
    def transition(self, buffer_id, state):
        with self._lock:
            if buffer_id not in self._live: raise RuntimeError(f"unknown buffer: {buffer_id}")
            self._live[buffer_id]["state"]=state; self._uses[buffer_id]+=1
    def release(self, buffer_id):
        with self._lock:
            if buffer_id not in self._live: raise RuntimeError(f"double release: {buffer_id}")
            del self._live[buffer_id]
    def report(self):
        with self._lock: return {"live_buffers":len(self._live),"buffers":dict(self._live),"transition_counts":dict(self._uses),"physical_memory":"not measured"}
