from collections import defaultdict

def find_timeouts(events, timeout_ms):
    state = defaultdict(dict)
    for e in events:
        if e.request_id:
            state[e.request_id][e.kind] = e
            if e.stage:
                state[e.request_id]["last_stage"] = e
    now = max((e.timestamp_ns for e in events), default=0)
    findings=[]
    for rid, x in state.items():
        if "submitted" in x and not ({"completed", "cancelled", "failed"} & x.keys()):
            age=(now-x["submitted"].timestamp_ns)/1e6
            if age >= timeout_ms:
                findings.append({"request_id":rid,"age_ms":age,
                                 "last_stage":x.get("last_stage", x["submitted"]).stage,
                                 "severity":"timeout"})
    return findings
