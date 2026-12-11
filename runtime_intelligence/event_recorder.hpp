// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include <ostream>
#include <optional>
namespace runtime_intelligence {
enum class EventType { RequestSubmitted, RequestQueued, RequestProcessing, BufferSubmitted, BufferReturned, RequestCompleted, RequestCancelled, RequestFailed, FrameDropped, Error };
struct RuntimeEvent { uint64_t sequence{}, timestamp_ns{}; EventType type{}; std::string request_id, buffer_id, stage, status; };
class EventRecorder {
public:
 explicit EventRecorder(size_t capacity = 4096) : capacity_(capacity), events_(capacity) {}
 uint64_t record(EventType type, std::string request = {}, std::string buffer = {}, std::string stage = {}, std::string status = {}, std::optional<uint64_t> timestamp_ns = std::nullopt);
 std::vector<RuntimeEvent> snapshot() const;
 void write_json_lines(std::ostream &out) const;
 size_t lost_events() const { std::lock_guard l(mutex_); return lost_events_; }
 size_t size() const { std::lock_guard l(mutex_); return size_; }
private:
 size_t capacity_;
 mutable std::mutex mutex_;
 std::vector<RuntimeEvent> events_;
 size_t head_{}, size_{};
 uint64_t next_sequence_{1};
 size_t lost_events_{};
};
const char *event_type_name(EventType type);
}
