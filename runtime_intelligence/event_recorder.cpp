// SPDX-License-Identifier: LGPL-2.1-or-later
#include "event_recorder.hpp"
#include <chrono>
#include <ostream>
namespace runtime_intelligence {
static void json(std::ostream &out, const std::string &s) { out << '"'; for(unsigned char c:s) { switch(c) { case '"': case '\\': out << '\\' << c; break; case '\n': out << "\\n"; break; case '\r': out << "\\r"; break; case '\t': out << "\\t"; break; default: if(c < 0x20) out << "\\u00" << "0123456789abcdef"[(c>>4)&15] << "0123456789abcdef"[c&15]; else out << c; } } out << '"'; }
const char *event_type_name(EventType t) { switch(t) { case EventType::RequestSubmitted:return "request_submitted"; case EventType::RequestQueued:return "request_queued"; case EventType::RequestProcessing:return "request_processing"; case EventType::BufferSubmitted:return "buffer_submitted"; case EventType::BufferReturned:return "buffer_returned"; case EventType::RequestCompleted:return "request_completed"; case EventType::RequestCancelled:return "request_cancelled"; case EventType::RequestFailed:return "request_failed"; case EventType::FrameDropped:return "frame_dropped"; default:return "error"; } }
uint64_t EventRecorder::record(EventType type, std::string request, std::string buffer, std::string stage, std::string status, std::optional<uint64_t> ts) {
 if (!ts)
  ts=static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
 std::lock_guard l(mutex_);
 RuntimeEvent e{next_sequence_++,*ts,type,std::move(request),std::move(buffer),std::move(stage),std::move(status)};
 if (!capacity_) { ++lost_events_; return e.sequence; }
 const size_t index = (head_ + size_) % capacity_;
 if (size_ == capacity_) {
  events_[head_] = std::move(e);
  head_ = (head_ + 1) % capacity_;
  ++lost_events_;
 } else {
  events_[index] = std::move(e);
  ++size_;
 }
 return next_sequence_ - 1;
}
std::vector<RuntimeEvent> EventRecorder::snapshot() const {
 std::lock_guard l(mutex_);
 std::vector<RuntimeEvent> out;
 out.reserve(size_);
 for (size_t i = 0; i < size_; ++i)
  out.push_back(events_[(head_ + i) % capacity_]);
 return out;
}
void EventRecorder::write_json_lines(std::ostream &out) const { for(const auto &e:snapshot()) { out << "{\"sequence\":" << e.sequence << ",\"timestamp_ns\":" << e.timestamp_ns << ",\"type\":"; json(out,event_type_name(e.type)); out << ",\"request_id\":"; json(out,e.request_id); out << ",\"buffer_id\":"; json(out,e.buffer_id); out << ",\"stage\":"; json(out,e.stage); out << ",\"status\":"; json(out,e.status); out << "}\n"; } }
}
