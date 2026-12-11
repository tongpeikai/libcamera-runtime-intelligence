import subprocess, unittest
from runtime_intelligence.trace_adapter import parse_trace
from runtime_intelligence.events import EventLog
from runtime_intelligence.analyzer import analyze_events

class TraceAndLifecycleTest(unittest.TestCase):
    def test_json_trace_replay(self):
        events=parse_trace('{"timestamp_ns":100,"event":"request_queued","request_id":"r1"}\n{"timestamp_ns":200,"event":"request_complete","request_id":"r1"}')
        self.assertEqual(analyze_events(events)['requests_completed'],1)
    def test_text_trace_replay(self):
        events=parse_trace('1.000 request_queued request=r2\n1.010 request_complete request=r2')
        self.assertEqual(events[0].request_id,'r2'); self.assertEqual(len(events),2)
    def test_outcome_and_queue_semantics(self):
        events=parse_trace('{"timestamp_ns":100,"event":"request_submitted","request_id":"ok"}\n'
                           '{"timestamp_ns":110,"event":"request_queued","request_id":"ok"}\n'
                           '{"timestamp_ns":130,"event":"request_processing","request_id":"ok"}\n'
                           '{"timestamp_ns":150,"event":"request_complete","request_id":"ok"}\n'
                           '{"timestamp_ns":200,"event":"request_submitted","request_id":"drop"}\n'
                           '{"timestamp_ns":210,"event":"frame_dropped","request_id":"drop"}\n'
                           '{"timestamp_ns":300,"event":"request_submitted","request_id":"fail"}\n'
                           '{"timestamp_ns":310,"event":"request_failed","request_id":"fail"}')
        result=analyze_events(events)
        self.assertEqual((result['requests_completed'], result['frame_drops'], result['failed']), (1, 1, 1))
        self.assertEqual(result['queue_wait_ms']['mean'], 0.00002)

if __name__=='__main__': unittest.main()
