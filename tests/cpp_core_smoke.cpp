#include "../runtime_intelligence/event_recorder.hpp"
#include "../runtime_intelligence/pipeline_analyzer.hpp"
#include "../runtime_intelligence/dmabuf_guard.hpp"
#include "../runtime_intelligence/resource_advisor.hpp"
#include "../runtime_intelligence/request_lifecycle.hpp"
#include "../runtime_intelligence/media_topology_backend.hpp"
#include <cassert>
#include <fcntl.h>
#include <thread>
#include <vector>
#include <sstream>
#include <cstring>
#include <cerrno>
#include <limits>
using namespace runtime_intelligence;
int main() {
 EventRecorder zero(0); zero.record(EventType::Error); assert(zero.size()==0 && zero.lost_events()==1);
 EventRecorder rec(2); rec.record(EventType::RequestSubmitted,"r"); rec.record(EventType::RequestCompleted,"r"); rec.record(EventType::Error); auto ring=rec.snapshot(); assert(rec.size()==2 && rec.lost_events()==1 && ring.front().sequence==2);
 std::ostringstream json; rec.record(EventType::Error,"quote\" newline\n"); rec.write_json_lines(json); assert(json.str().find("sequence") != std::string::npos && json.str().find("\\\"") != std::string::npos);
 EventRecorder concurrent(10000); std::vector<std::thread> workers; for(int n=0;n<4;++n) workers.emplace_back([&]{for(int i=0;i<1000;++i) concurrent.record(EventType::BufferReturned);}); for(auto &t:workers)t.join(); assert(concurrent.size()==4000 && concurrent.lost_events()==0);
 EventRecorder many(4096); many.record(EventType::RequestSubmitted,"r1",{},"queued",{},100); many.record(EventType::RequestQueued,"r1",{},"queued",{},110); many.record(EventType::RequestCompleted,"r1",{},"done",{},120); auto s=analyze(many.snapshot()); assert(s.completed==1 && s.p50_ms==0.00002);
 EventRecorder edge(32); edge.record(EventType::RequestSubmitted,"z",{},"queued",{},0); edge.record(EventType::RequestCompleted,"z",{},"done",{},0); edge.record(EventType::RequestSubmitted,"reuse",{},"queued",{},10); edge.record(EventType::RequestSubmitted,"reuse",{},"queued",{},20); edge.record(EventType::RequestSubmitted,"cancel",{},"queued",{},25); edge.record(EventType::RequestCancelled,"cancel",{},"queued",{},30); edge.record(EventType::RequestSubmitted,"drop",{},"queued",{},40); edge.record(EventType::FrameDropped,"drop",{},"drop",{},45); edge.record(EventType::RequestSubmitted,"fail",{},"queued",{},50); edge.record(EventType::RequestFailed,"fail",{},"error",{},55); auto es=analyze(edge.snapshot()); assert(es.completed==1 && es.cancelled==1 && es.drops==1 && es.failed==1 && es.incomplete==1);
 EventRecorder queue(8); queue.record(EventType::RequestSubmitted,"q",{},"submitted",{},100); queue.record(EventType::RequestQueued,"q",{},"queued",{},110); queue.record(EventType::RequestProcessing,"q",{},"processing",{},130); queue.record(EventType::RequestCompleted,"q",{},"done",{},150); assert(analyze(queue.snapshot()).queue_wait_mean_ms==0.00002);
 RequestLifecycle life; assert(life.submitted("a",10)); assert(!life.submitted("a",11)); assert(life.progressed("a","processing",12)); assert(life.completed("a",20)); assert(!life.completed("a",21)); life.clear_finished(); assert(life.snapshot().empty());
 DmaBufGuard guard; guard.register_buffer(1,OwnedFd(::open("/dev/null",O_RDONLY))); guard.begin_use(1); assert(guard.active_uses(1)==1 && guard.total_uses(1)==1); bool busy=false; try { guard.release(1); } catch(const std::logic_error &) { busy=true; } assert(busy); guard.end_use(1); guard.release(1); assert(guard.live()==0);
 auto b=estimate(CameraBudget{"cam",640,480,4,30,PixelFormat::NV12},64); assert(b.stride==640 && b.frame_bytes==460800 && b.pool_bytes==1843200);
 auto y=estimate(CameraBudget{"yuyv",3,3,1,1,PixelFormat::YUYV},4); assert(y.stride==8 && y.frame_bytes==24);
 auto rgb=estimate(CameraBudget{"rgb",3,2,1,1,PixelFormat::RGB24},4); assert(rgb.stride==12 && rgb.frame_bytes==24);
 auto odd=estimate(CameraBudget{"odd",3,3,1,1,PixelFormat::NV12},4); assert(odd.stride==4 && odd.frame_bytes==20);
 bool bad=false; try { estimate(CameraBudget{"nan",1,1,1,std::numeric_limits<double>::quiet_NaN(),PixelFormat::NV12}); } catch(const std::invalid_argument &) { bad=true; } assert(bad);
 int entity=0; auto topo=enumerate_entities([&](unsigned long req, void *ptr){auto *e=static_cast<media_entity_desc *>(ptr); if(req!=MEDIA_IOC_ENUM_ENTITIES)return -1; if(entity++==0){e->id=7;e->pads=1;e->links=2;std::strncpy(e->name,"sensor",sizeof(e->name));return 0;} errno=EINVAL; return -1;}); assert(topo.complete && topo.entities.size()==1 && topo.entities[0].id==7);
 RequestLifecycle invalid; assert(invalid.submitted("x", 10)); assert(!invalid.progressed("x", "late", 9)); assert(!invalid.completed("x", 11, "arbitrary")); assert(invalid.cancelled("x", 12));
 return 0;
}
