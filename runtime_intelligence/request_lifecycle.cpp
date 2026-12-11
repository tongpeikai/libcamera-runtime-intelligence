// SPDX-License-Identifier: LGPL-2.1-or-later
#include "request_lifecycle.hpp"

namespace runtime_intelligence {
bool RequestLifecycle::submitted(const std::string &id, uint64_t t, std::string stage)
{
	std::lock_guard lock(mutex_);
	if (id.empty() || requests_.count(id)) return false;
	requests_.emplace(id, RequestDiagnostic{id, std::move(stage), RequestState::Submitted, t, 0, t, false});
	return true;
}
bool RequestLifecycle::progressed(const std::string &id, std::string stage, uint64_t t)
{
	std::lock_guard lock(mutex_);
	auto it = requests_.find(id);
	if (it == requests_.end() || it->second.terminal || t < it->second.last_stage_ns) return false;
	it->second.state = stage == "queued" ? RequestState::Queued : RequestState::Processing;
	it->second.last_stage = std::move(stage);
	it->second.last_stage_ns = t;
	return true;
}
bool RequestLifecycle::completed(const std::string &id, uint64_t t, std::string status)
{
	std::lock_guard lock(mutex_);
	auto it = requests_.find(id);
	if (it == requests_.end() || it->second.terminal || status != "complete" || t < it->second.last_stage_ns) return false;
	it->second.state = RequestState::Completed;
	it->second.last_stage = "completed";
	it->second.last_stage_ns = t;
	it->second.completed_ns = t;
	it->second.terminal = true;
	return true;
}
bool RequestLifecycle::cancelled(const std::string &id, uint64_t t)
{
	std::lock_guard lock(mutex_);
	auto it = requests_.find(id);
	if (it == requests_.end() || it->second.terminal || t < it->second.last_stage_ns) return false;
	it->second.state = RequestState::Cancelled;
	it->second.last_stage = "cancelled";
	it->second.last_stage_ns = t;
	it->second.completed_ns = t;
	it->second.terminal = true;
	return true;
}
bool RequestLifecycle::failed(const std::string &id, uint64_t t, std::string stage)
{
	std::lock_guard lock(mutex_);
	auto it = requests_.find(id);
	if (it == requests_.end() || it->second.terminal || t < it->second.last_stage_ns) return false;
	it->second.state = RequestState::Failed;
	it->second.last_stage = std::move(stage);
	it->second.last_stage_ns = t;
	it->second.completed_ns = t;
	it->second.terminal = true;
	return true;
}
void RequestLifecycle::clear_finished()
{
	std::lock_guard lock(mutex_);
	for (auto it = requests_.begin(); it != requests_.end();)
		if (it->second.terminal) it = requests_.erase(it); else ++it;
}
std::vector<RequestDiagnostic> RequestLifecycle::outstanding(uint64_t now, uint64_t timeout) const
{
	std::lock_guard lock(mutex_);
	std::vector<RequestDiagnostic> out;
	for (const auto &[id, request] : requests_)
		if (!request.terminal && now >= request.submitted_ns && now - request.submitted_ns >= timeout) out.push_back(request);
	return out;
}
std::vector<RequestDiagnostic> RequestLifecycle::snapshot() const
{
	std::lock_guard lock(mutex_);
	std::vector<RequestDiagnostic> out;
	for (const auto &[id, request] : requests_) out.push_back(request);
	return out;
}
}
