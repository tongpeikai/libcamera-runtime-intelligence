#include "../runtime_intelligence/event_recorder.hpp"
#include "../runtime_intelligence/pipeline_analyzer.hpp"
#include "../runtime_intelligence/dmabuf_guard.hpp"
#include "../runtime_intelligence/resource_advisor.hpp"
#include "../runtime_intelligence/request_lifecycle.hpp"
#include <cassert>
#include <fcntl.h>
#include <thread>
#include <vector>
#include <sstream>
using namespace runtime_intelligence;
int main() {
 EventRecorder rec(2); rec.record(EventType::RequestSubmitted,"r"); rec.record(EventType::RequestCompleted,"r"); rec.record(EventType::Error); assert(rec.size()==2 && rec.lost_events()==1);
 std::ostringstream json; rec.write_json_lines(json); assert(json.str().find("sequence") != std::string::npos);
 EventRecorder concurrent(10000); std::vector<std::thread> workers; for(int n=0;n<4;++n) workers.emplace_back([&]{for(int i=0;i<1000;++i) concurrent.record(EventType::BufferReturned);}); for(auto &t:workers)t.join(); assert(concurrent.size()==4000 && concurrent.lost_events()==0);
 EventRecorder many(4096); many.record(EventType::RequestSubmitted,"r1",{},"queued",{},100); many.record(EventType::RequestQueued,"r1",{},"queued",{},110); many.record(EventType::RequestCompleted,"r1",{},"done",{},120); auto s=analyze(many.snapshot()); assert(s.completed==1 && s.p50_ms==0.00002);
 RequestLifecycle life; assert(life.submitted("a",10)); assert(!life.submitted("a",11)); assert(life.progressed("a","processing",12)); assert(life.completed("a",20)); assert(!life.completed("a",21)); life.clear_finished(); assert(life.snapshot().empty());
 DmaBufGuard guard; guard.register_buffer(1,OwnedFd(::open("/dev/null",O_RDONLY))); guard.use(1); assert(guard.live()==1); guard.release(1); assert(guard.live()==0);
 auto b=estimate(CameraBudget{"cam",640,480,4,30,PixelFormat::NV12},64); assert(b.stride==640 && b.pool_bytes==1843200);
 return 0;
}
