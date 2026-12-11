// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <cstdint>
#include <stdexcept>
#include <string>
namespace runtime_intelligence { enum class PixelFormat { NV12, YUYV, RGB24 }; struct CameraBudget { std::string name; uint32_t width{},height{},buffers{}; double fps{}; PixelFormat format{}; }; struct BudgetResult { uint64_t stride{}, frame_bytes{}, pool_bytes{}, bandwidth_bytes_s{}; bool estimated{true}; }; BudgetResult estimate(const CameraBudget&, uint32_t alignment=1); }
