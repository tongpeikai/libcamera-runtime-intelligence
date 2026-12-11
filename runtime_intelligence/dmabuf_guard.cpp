// SPDX-License-Identifier: LGPL-2.1-or-later
#include "dmabuf_guard.hpp"
#include <fcntl.h>
namespace runtime_intelligence {
void DmaBufGuard::register_buffer(int id, OwnedFd fd) {
 std::lock_guard lock(mutex_);
 if (fd.get() < 0 || ::fcntl(fd.get(), F_GETFD) == -1) throw std::invalid_argument("invalid DMA-BUF fd");
 if (buffers_.count(id)) throw std::logic_error("duplicate buffer");
 buffers_.emplace(id, std::move(fd));
 uses_[id] = {};
}
void DmaBufGuard::begin_use(int id) {
 std::lock_guard lock(mutex_);
 if (!buffers_.count(id)) throw std::logic_error("unknown buffer");
 auto &usage = uses_.at(id);
 ++usage.active;
 ++usage.total;
}
void DmaBufGuard::end_use(int id) {
 std::lock_guard lock(mutex_);
 auto it = uses_.find(id);
 if (it == uses_.end() || !it->second.active) throw std::logic_error("use underflow");
 --it->second.active;
}
void DmaBufGuard::release(int id) {
 std::lock_guard lock(mutex_);
 auto buffer = buffers_.find(id);
 if (buffer == buffers_.end()) throw std::logic_error("double release");
 if (uses_.at(id).active) throw std::logic_error("buffer is in use");
 buffers_.erase(buffer);
 uses_.erase(id);
}
size_t DmaBufGuard::live() const { std::lock_guard lock(mutex_); return buffers_.size(); }
size_t DmaBufGuard::active_uses(int id) const { std::lock_guard lock(mutex_); return uses_.at(id).active; }
size_t DmaBufGuard::total_uses(int id) const { std::lock_guard lock(mutex_); return uses_.at(id).total; }
}
