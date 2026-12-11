import argparse, json, time
from .events import EventLog
from .analyzer import analyze_events
def run(rounds=100, interval_ms=1):
    log=EventLog(); start=time.monotonic_ns()
    for i in range(rounds):
        rid=str(i); t=start+i*interval_ms*1_000_000
        log.record('submitted',rid,timestamp_ns=t); log.record('completed',rid,timestamp_ns=t+500_000)
    result=analyze_events(log.snapshot()); result.update({'rounds':rounds,'mode':'synthetic deterministic lifecycle'})
    return result
if __name__=='__main__':
    p=argparse.ArgumentParser(); p.add_argument('-n','--rounds',type=int,default=100); p.add_argument('--interval-ms',type=int,default=1); p.add_argument('-o','--output'); a=p.parse_args(); out=json.dumps(run(a.rounds,a.interval_ms),indent=2); print(out); open(a.output,'w').write(out) if a.output else None
