#pragma once

#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <string>
#include <thread>
#include <vector>

namespace trace {
struct Event {
  const char *name;
  const char *category;
  uint64_t timestamp_ns;
  uint32_t tid;
  char phase; // 'B' or 'E'
  size_t arg0, arg1;
};

class Tracer {
public:
  static Tracer &instance() {
    static Tracer t;
    return t;
  }

  void enable(size_t max_events = 100'000) {
    enabled_ = true;
    max_events_ = max_events;
    start_ = std::chrono::steady_clock::now();
    events_.clear();
    events_.reserve(max_events);
  }

  void disable() { enabled_ = false; }
  [[nodiscard]] bool enabled() const { return enabled_; }

  void begin(const char *cat, const char *name, size_t a0 = 0, size_t a1 = 0) {
    if (events_.size() >= max_events_) return;
    events_.push_back({name, cat, now_ns(), tid(), 'B', a0, a1});
  }

  void end(const char *cat, const char *name) {
    if (events_.size() >= max_events_) return;
    events_.push_back({name, cat, now_ns(), tid(), 'E', 0, 0});
  }

  void dump(const std::string &path) const {
    std::ofstream out(path);
    out << "{\"traceEvents\":[\n";
    for (size_t i = 0; i < events_.size(); ++i) {
      const auto &e = events_[i];
      out << "{\"cat\":\"" << e.category << "\",\"name\":\"" << e.name
          << "\",\"ph\":\"" << e.phase
          << "\",\"ts\":" << (e.timestamp_ns / 1000) << "." << std::setfill('0')
          << std::setw(3) << (e.timestamp_ns % 1000) << ",\"tid\":" << e.tid
          << ",\"pid\":1";
      if (e.phase == 'B' && (e.arg0 || e.arg1)) {
        out << ",\"args\":{";
        if (e.arg0)
          out << "\"n\":" << e.arg0;
        if (e.arg0 && e.arg1)
          out << ",";
        if (e.arg1)
          out << "\"m\":" << e.arg1;
        out << "}";
      }
      out << "}";
      if (i + 1 < events_.size())
        out << ",";
      out << "\n";
    }
    out << "]}\n";
  }

private:
  [[nodiscard]] uint64_t now_ns() const {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now() - start_)
            .count());
  }

  static uint32_t tid() {
    static thread_local uint32_t id = [] {
      return static_cast<uint32_t>(
          std::hash<std::thread::id>{}(std::this_thread::get_id()) & 0xFFFF);
    }();
    return id;
  }

  bool enabled_ = false;
  size_t max_events_ = 100'000;
  std::chrono::steady_clock::time_point start_;
  std::vector<Event> events_;
};

struct ScopedTrace {
  const char *cat;
  const char *name;

  ScopedTrace(const char *c, const char *n, size_t a0 = 0, size_t a1 = 0)
      : cat(c), name(n) {
    Tracer::instance().begin(cat, name, a0, a1);
  }

  ~ScopedTrace() { Tracer::instance().end(cat, name); }
};
} // namespace trace

// Use __COUNTER__ not __LINE__ to avoid collisions from macros on same line
#define TRACE_CAT_(a, b) a##b
#define TRACE_CAT(a, b) TRACE_CAT_(a, b)

#define TRACE_SCOPE(cat, name)                                                 \
  trace::ScopedTrace TRACE_CAT(_trace_, __COUNTER__)(cat, name)

#define TRACE_SCOPE_ARGS(cat, name, a0, a1)                                    \
  trace::ScopedTrace TRACE_CAT(_trace_, __COUNTER__)(cat, name, a0, a1)

#define TRACE_ENABLE(...) trace::Tracer::instance().enable(__VA_ARGS__)
#define TRACE_DUMP(path) trace::Tracer::instance().dump(path)

#define TRACE_BEGIN(cat, name, ...)                                            \
  trace::Tracer::instance().begin(cat, name, ##__VA_ARGS__)

#define TRACE_END(cat, name) trace::Tracer::instance().end(cat, name)
