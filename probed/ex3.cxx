#include <cstdio>

#include "../src/timing.hxx"
#include "../src/trace.hxx"

int main() {
  TRACE_ENABLE();
  {
    timing::timeit _("ex3 probed");

    int n;
    ::scanf("%d", &n);

    uint64_t s = 0;
    for (int i = 0; i < n; i++) {
      TRACE_SCOPE_ARGS("io", "scanf", i, 0);
      uint64_t x;
      scanf("%llu", &x);
      s ^= x;
    }
    ::printf("%llu\n", s);
  }
  TRACE_DUMP("probed/ex3.trace.json");
}
