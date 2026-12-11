// SPDX-License-Identifier: LGPL-2.1-or-later
#include "resource_advisor.hpp"
namespace runtime_intelligence { BudgetResult estimate(const CameraBudget& c,uint32_t a){if(!c.width||!c.height||!c.buffers||c.fps<0||!a)throw std::invalid_argument("invalid camera budget"); uint64_t bpp=c.format==PixelFormat::YUYV?2:c.format==PixelFormat::RGB24?3:1; uint64_t stride=((c.width*bpp+a-1)/a)*a; uint64_t frame=stride*c.height*(c.format==PixelFormat::NV12?3:2)/ (c.format==PixelFormat::NV12?2:1); return {stride,frame,frame*c.buffers,static_cast<uint64_t>(frame*c.fps)};} }
