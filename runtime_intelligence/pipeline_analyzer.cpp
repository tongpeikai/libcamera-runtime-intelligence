// SPDX-License-Identifier: LGPL-2.1-or-later
#include "pipeline_analyzer.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>
namespace runtime_intelligence {
static double percentile(std::vector<double> v, double p) { if(v.empty()) return 0; std::sort(v.begin(),v.end()); double x=(v.size()-1)*p, a=std::floor(x); return v[a]+(v[std::min<size_t>(a+1,v.size()-1)]-v[a])*(x-a); }
PerformanceStats analyze(const std::vector<RuntimeEvent> &events) {
 PerformanceStats out{}; struct T{uint64_t submit{}, queue{}, done{}; bool has_submit{}, has_queue{}, has_done{}, cancelled{};}; std::unordered_map<std::string,T> m;
 for (const auto &e : events) {
  if (e.request_id.empty()) continue;
  auto &t = m[e.request_id];
  if (e.type == EventType::RequestSubmitted) {
   t = {};
   t.submit = e.timestamp_ns;
   t.has_submit = true;
  } else if (e.type == EventType::RequestQueued && t.has_submit && !t.has_done && !t.cancelled) {
   t.queue = e.timestamp_ns;
   t.has_queue = true;
  } else if (e.type == EventType::RequestCompleted && t.has_submit && !t.has_done && !t.cancelled) {
   if (e.timestamp_ns >= t.submit) { t.done = e.timestamp_ns; t.has_done = true; }
  } else if (e.type == EventType::RequestCancelled && t.has_submit && !t.has_done) {
   t.cancelled = true;
  } else if (e.type == EventType::RequestFailed && t.has_submit && !t.has_done && !t.cancelled) {
   t.cancelled = true;
  }
 }
 std::vector<double> lat, intervals, waits; std::vector<uint64_t> done;
 for (const auto &[id, t] : m) {
  if (t.cancelled) {
   ++out.cancelled;
   continue;
  }
  if (t.has_submit && !t.has_done && !t.cancelled) ++out.incomplete;
  if (t.has_done && t.done >= t.submit) {
   lat.push_back((t.done - t.submit) / 1e6);
   done.push_back(t.done);
   if (t.has_queue && t.queue >= t.submit) waits.push_back((t.queue - t.submit) / 1e6);
  }
 }
 std::sort(done.begin(),done.end()); for(size_t i=1;i<done.size();++i) if(done[i]>=done[i-1]) intervals.push_back((done[i]-done[i-1])/1e6);
 out.completed=lat.size(); out.p50_ms=percentile(lat,.50); out.p95_ms=percentile(lat,.95); out.p99_ms=percentile(lat,.99); if(!intervals.empty()){ double sum=0; for(double x:intervals)sum+=x; out.mean_interval_ms=sum/intervals.size(); out.fps=1000/out.mean_interval_ms; double var=0; for(double x:intervals)var+=(x-out.mean_interval_ms)*(x-out.mean_interval_ms); out.jitter_stddev_ms=std::sqrt(var/intervals.size()); } if(!waits.empty()){ for(double x:waits)out.queue_wait_mean_ms+=x; out.queue_wait_mean_ms/=waits.size(); } return out;
}
}
