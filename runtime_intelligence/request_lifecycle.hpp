// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace runtime_intelligence {
enum class RequestState { Submitted, Queued, Processing, Completed, Cancelled, Failed };
struct RequestDiagnostic { std::string id, last_stage; RequestState state{RequestState::Submitted}; uint64_t submitted_ns{}, completed_ns{}, last_stage_ns{}; bool terminal{}; };
class RequestLifecycle {
public:
	bool submitted(const std::string &id, uint64_t timestamp_ns, std::string stage = "queued");
	bool progressed(const std::string &id, std::string stage, uint64_t timestamp_ns);
	bool completed(const std::string &id, uint64_t timestamp_ns, std::string status = "complete");
	bool cancelled(const std::string &id, uint64_t timestamp_ns);
	bool failed(const std::string &id, uint64_t timestamp_ns, std::string stage = "error");
	void clear_finished();
	std::vector<RequestDiagnostic> outstanding(uint64_t now_ns, uint64_t timeout_ns) const;
	std::vector<RequestDiagnostic> snapshot() const;
private:
	mutable std::mutex mutex_;
	std::unordered_map<std::string, RequestDiagnostic> requests_;
};
}
