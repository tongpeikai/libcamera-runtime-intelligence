// SPDX-License-Identifier: LGPL-2.1-or-later
#include "pipeline_analyzer.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace runtime_intelligence {
static double percentile(std::vector<double> values, double p)
{
	if (values.empty()) return 0;
	std::sort(values.begin(), values.end());
	double position = (values.size() - 1) * p;
	size_t lower = static_cast<size_t>(std::floor(position));
	size_t upper = std::min(lower + 1, values.size() - 1);
	return values[lower] + (values[upper] - values[lower]) * (position - lower);
}

PerformanceStats analyze(const std::vector<RuntimeEvent> &events)
{
	PerformanceStats out{};
	struct RequestTimes {
		uint64_t submit{}, queue{}, processing{}, done{};
		bool has_submit{}, has_queue{}, has_processing{}, has_done{};
		bool cancelled{}, failed{}, dropped{};
	};
	std::unordered_map<std::string, RequestTimes> requests;

	for (const auto &event : events) {
		if (event.request_id.empty()) continue;
		auto &request = requests[event.request_id];
		switch (event.type) {
		case EventType::RequestSubmitted:
			request = {};
			request.submit = event.timestamp_ns;
			request.has_submit = true;
			break;
		case EventType::RequestQueued:
			if (request.has_submit && !request.has_done && !request.cancelled && !request.failed)
				request.queue = event.timestamp_ns, request.has_queue = true;
			break;
		case EventType::RequestProcessing:
			if (request.has_submit && !request.has_done && !request.cancelled && !request.failed &&
				(!request.has_processing || event.timestamp_ns >= request.processing))
				request.processing = event.timestamp_ns, request.has_processing = true;
			break;
		case EventType::RequestCompleted:
			if (request.has_submit && !request.has_done && !request.cancelled && !request.failed &&
				event.timestamp_ns >= request.submit)
				request.done = event.timestamp_ns, request.has_done = true;
			break;
		case EventType::RequestCancelled:
			if (request.has_submit && !request.has_done && !request.failed) request.cancelled = true;
			break;
		case EventType::RequestFailed:
			if (request.has_submit && !request.has_done && !request.cancelled) request.failed = true;
			break;
		case EventType::FrameDropped:
			if (request.has_submit && !request.has_done && !request.cancelled && !request.failed) request.dropped = true;
			break;
		default:
			break;
		}
	}

	std::vector<double> latencies, intervals, waits;
	std::vector<uint64_t> completed_times;
	for (const auto &[id, request] : requests) {
		if (request.cancelled) { ++out.cancelled; continue; }
		if (request.failed) { ++out.failed; continue; }
		if (request.dropped) { ++out.drops; continue; }
		if (request.has_submit && !request.has_done) { ++out.incomplete; continue; }
		if (!request.has_done) continue;
		latencies.push_back((request.done - request.submit) / 1e6);
		completed_times.push_back(request.done);
		if (request.has_queue && request.has_processing && request.processing >= request.queue)
			waits.push_back((request.processing - request.queue) / 1e6);
	}

	std::sort(completed_times.begin(), completed_times.end());
	for (size_t i = 1; i < completed_times.size(); ++i) {
		if (completed_times[i] > completed_times[i - 1])
			intervals.push_back((completed_times[i] - completed_times[i - 1]) / 1e6);
	}
	out.completed = latencies.size();
	out.p50_ms = percentile(latencies, .50);
	out.p95_ms = percentile(latencies, .95);
	out.p99_ms = percentile(latencies, .99);
	if (!intervals.empty()) {
		for (double interval : intervals) out.mean_interval_ms += interval;
		out.mean_interval_ms /= intervals.size();
		out.fps = out.mean_interval_ms > 0 ? 1000 / out.mean_interval_ms : 0;
		for (double interval : intervals) {
			double delta = interval - out.mean_interval_ms;
			out.jitter_stddev_ms += delta * delta;
		}
		out.jitter_stddev_ms = std::sqrt(out.jitter_stddev_ms / intervals.size());
	}
	for (double wait : waits) out.queue_wait_mean_ms += wait;
	if (!waits.empty()) out.queue_wait_mean_ms /= waits.size();
	return out;
}
}
