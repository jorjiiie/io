#include <cstdint>
#include <cstdio>
#include <thread>
#include <vector>

#include "../src/timing.hxx"
#include "../src/trace.hxx"

static char buf[1 << 29]; // 512 MB

static inline uint64_t getint(const char *&p, const char *end) {
  while (p < end && *p < '0') ++p;
  uint64_t x = 0;
  while (p < end && *p >= '0') x = x * 10 + (*p++ - '0');
  return x;
}

static const char *next_line(const char *p, const char *end) {
  while (p < end && *p != '\n') ++p;
  return p < end ? p + 1 : end;
}

static uint64_t xor_chunk(const char *begin, const char *end) {
  uint64_t s = 0;
  const char *p = begin;
  while (p < end) {
    s ^= getint(p, end);
  }
  return s;
}

int main() {
  TRACE_ENABLE();
  {
    timing::timeit _("ex7 probed");

    size_t len = fread(buf, 1, sizeof(buf), stdin);
    const char *file_end = buf + len;
    const char *body = next_line(buf, file_end);

    unsigned nthreads = std::thread::hardware_concurrency();
    if (nthreads == 0) nthreads = 4;

    size_t body_len = file_end - body;
    std::vector<std::pair<const char *, const char *>> chunks(nthreads);
    const char *cur = body;
    for (unsigned i = 0; i < nthreads; i++) {
      const char *end;
      if (i == nthreads - 1) {
        end = file_end;
      } else {
        end = body + (body_len * (i + 1)) / nthreads;
        end = next_line(end, file_end);
      }
      chunks[i] = {cur, end};
      cur = end;
    }

    std::vector<uint64_t> results(nthreads, 0);
    std::vector<std::thread> threads;
    threads.reserve(nthreads);
    for (unsigned i = 0; i < nthreads; i++) {
      threads.emplace_back([&, i] {
        results[i] = xor_chunk(chunks[i].first, chunks[i].second);
      });
    }
    for (auto &t : threads) t.join();

    uint64_t s = 0;
    for (auto r : results) s ^= r;
    printf("%llu\n", s);
  }
  TRACE_DUMP("probed/ex7.trace.json");
}
