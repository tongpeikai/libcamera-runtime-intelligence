import unittest
import math
from runtime_intelligence.events import EventLog
from runtime_intelligence.analyzer import analyze_events
from runtime_intelligence.watchdog import find_timeouts
from runtime_intelligence.resource_advisor import CameraConfig, advise
from runtime_intelligence.dmabuf_guard import DmaBufGuard

class RuntimeIntelligenceTest(unittest.TestCase):
    def test_latency_and_fps(self):
        log=EventLog(); log.record('submitted','a',timestamp_ns=0); log.record('completed','a',timestamp_ns=2_000_000); log.record('submitted','b',timestamp_ns=10_000_000); log.record('completed','b',timestamp_ns=12_000_000)
        r=analyze_events(log.snapshot()); self.assertEqual(r['requests_completed'],2); self.assertEqual(r['latency_ms']['p50'],2)
    def test_watchdog(self):
        log=EventLog(); log.record('submitted','stuck',stage='queued',timestamp_ns=0); log.record('submitted','other',timestamp_ns=20_000_000); self.assertEqual(find_timeouts(log.snapshot(),10)[0]['request_id'],'stuck')
    def test_budget(self):
        r=advise([CameraConfig('cam0',640,480,'NV12',30,4)], memory_budget=1000); self.assertTrue(r['memory_over_budget']); self.assertTrue(r['cameras'][0]['estimate'])
    def test_budget_layout_and_invalid_values(self):
        odd=advise([CameraConfig('odd',3,3,'NV12',30,1)], alignment=4)['cameras'][0]
        self.assertEqual((odd['stride_bytes'], odd['frame_bytes']), (4, 20))
        self.assertEqual(advise([CameraConfig('y',3,3,'YUYV',1,1)], alignment=4)['cameras'][0]['frame_bytes'], 24)
        self.assertEqual(advise([CameraConfig('rgb',3,2,'RGB24',1,1)], alignment=4)['cameras'][0]['frame_bytes'], 24)
        for config in (CameraConfig('bad',0,1,'NV12',1,1), CameraConfig('nan',1,1,'NV12',math.nan,1), CameraConfig('inf',1,1,'NV12',math.inf,1)):
            with self.assertRaises(ValueError): advise([config])
    def test_dma_lifecycle(self):
        g=DmaBufGuard(); g.allocate('b0',4); g.transition('b0','in_use'); g.release('b0'); self.assertEqual(g.report()['live_buffers'],0)
        with self.assertRaises(RuntimeError): g.release('b0')
    def test_watchdog_last_stage_and_terminal_state(self):
        log=EventLog(); log.record('submitted','stuck',stage='queued',timestamp_ns=0); log.record('progress','stuck',stage='isp',timestamp_ns=5_000_000)
        self.assertEqual(find_timeouts(log.snapshot(),4)[0]['last_stage'],'isp')

if __name__=='__main__': unittest.main()
