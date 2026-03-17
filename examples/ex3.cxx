#include <cstdio>

#include "../src/timing.hxx"

int main() {
  timing::timeit _("ex3: scanf");
  int n;
  ::scanf("%d", &n);

  uint64_t s = 0;
  for (int i = 0; i < n; i++) {
    uint64_t x;
    scanf("%llu", &x);
    s ^= x;
  }
  ::printf("%llu\n", s);
}
