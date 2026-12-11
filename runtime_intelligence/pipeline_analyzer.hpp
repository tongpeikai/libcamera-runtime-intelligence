// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include "event_recorder.hpp"
#include <cstddef>
namespace runtime_intelligence { struct PerformanceStats { size_t completed{}, drops{}, cancelled{}, failed{}, incomplete{}; double fps{}, p50_ms{}, p95_ms{}, p99_ms{}, mean_interval_ms{}, jitter_stddev_ms{}, queue_wait_mean_ms{}; }; PerformanceStats analyze(const std::vector<RuntimeEvent> &events); }
