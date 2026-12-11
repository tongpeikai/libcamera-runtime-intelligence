// SPDX-License-Identifier: LGPL-2.1-or-later
#include "resource_advisor.hpp"
#include <cmath>
#include <limits>
namespace runtime_intelligence {
static uint64_t checked_mul(uint64_t x, uint64_t y) { if (y && x > std::numeric_limits<uint64_t>::max() / y) throw std::overflow_error("resource estimate overflow"); return x * y; }
static uint64_t aligned(uint64_t value, uint32_t alignment) { const uint64_t add=alignment-1; if (value > std::numeric_limits<uint64_t>::max()-add) throw std::overflow_error("stride overflow"); return ((value+add)/alignment)*alignment; }
BudgetResult estimate(const CameraBudget& c, uint32_t alignment) {
 if (!c.width || !c.height || !c.buffers || !alignment || !std::isfinite(c.fps) || c.fps < 0) throw std::invalid_argument("invalid camera budget");
 uint64_t bytes_per_pixel = c.format == PixelFormat::YUYV ? 2 : c.format == PixelFormat::RGB24 ? 3 : 1;
 uint64_t stride = aligned(checked_mul(c.width, bytes_per_pixel), alignment);
 uint64_t frame;
 if (c.format == PixelFormat::NV12) {
  uint64_t chroma_rows = (static_cast<uint64_t>(c.height)+1)/2;
  frame = checked_mul(stride, static_cast<uint64_t>(c.height)+chroma_rows);
 } else frame = checked_mul(stride, c.height);
 uint64_t pool = checked_mul(frame, c.buffers);
 if (c.fps > std::numeric_limits<uint64_t>::max() / frame) throw std::overflow_error("bandwidth overflow");
 return {stride, frame, pool, static_cast<uint64_t>(frame*c.fps)};
}
}
