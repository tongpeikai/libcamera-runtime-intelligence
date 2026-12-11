// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <linux/media.h>
#include <cstdint>
#include <cerrno>
#include <functional>
#include <string>
#include <vector>
namespace runtime_intelligence {
struct TopologyEntity { uint32_t id{}, pads{}, links{}; std::string name; };
using IoctlFunction = std::function<int(unsigned long, void *)>;
struct TopologyResult { std::vector<TopologyEntity> entities; int error{}; bool complete{}; };
TopologyResult enumerate_entities(const IoctlFunction &ioctl);
}
