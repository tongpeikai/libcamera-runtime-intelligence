// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <unistd.h>
#include <mutex>
#include <unordered_map>
#include <stdexcept>
namespace runtime_intelligence {
class OwnedFd { public: explicit OwnedFd(int fd=-1):fd_(fd){} ~OwnedFd(){reset();} OwnedFd(const OwnedFd&)=delete; OwnedFd& operator=(const OwnedFd&)=delete; OwnedFd(OwnedFd&& o) noexcept:fd_(o.fd_){o.fd_=-1;} OwnedFd& operator=(OwnedFd&& o) noexcept{if(this!=&o){reset();fd_=o.fd_;o.fd_=-1;}return *this;} int get()const{return fd_;} int release(){int x=fd_;fd_=-1;return x;} void reset(int fd=-1){if(fd_>=0)::close(fd_);fd_=fd;} private:int fd_;};
class DmaBufGuard {
public:
 void register_buffer(int id, OwnedFd fd);
 void begin_use(int id);
 void end_use(int id);
 void use(int id) { begin_use(id); }
 void release(int id);
 size_t live() const;
 size_t active_uses(int id) const;
 size_t total_uses(int id) const;
private:
 struct Usage { size_t active{}; size_t total{}; };
 mutable std::mutex mutex_;
 std::unordered_map<int, OwnedFd> buffers_;
 std::unordered_map<int, Usage> uses_;
};
}
