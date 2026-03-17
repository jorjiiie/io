#include <cstdint>
#include <cstdio>

#include "../src/timing.hxx"
#include "../src/trace.hxx"

static char buf[1 << 29]; // 512 MB
static char *p = buf;

static inline uint64_t getint() {
  while (*p < '0') ++p;
  uint64_t x = 0;
  while (*p >= '0') x = x * 10 + (*p++ - '0');
  return x;
}

int main() {
  TRACE_ENABLE();
  {
    timing::timeit _("ex4 probed");
    fread(buf, 1, sizeof(buf), stdin);

    int n = getint();
    uint64_t s = 0;
    for (int i = 0; i < n; i++) {
      TRACE_SCOPE_ARGS("io", "getint", i, 0);
      s ^= getint();
    }
    printf("%llu\n", s);
  }
  TRACE_DUMP("probed/ex4.trace.json");
}
