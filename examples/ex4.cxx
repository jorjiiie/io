#include <cstdint>
#include <cstdio>

#include "../src/timing.hxx"

static char buf[1 << 29]; // 512MB
static char *p = buf;

static inline uint64_t getint() {
  while (*p < '0')
    ++p;
  uint64_t x = 0;
  while (*p >= '0')
    x = x * 10 + (*p++ - '0');
  return x;
}

int main() {
  timing::timeit _("ex4: fread + getint");
  fread(buf, 1, sizeof(buf), stdin);

  int n = getint();
  uint64_t s = 0;
  for (int i = 0; i < n; i++) {
    s ^= getint();
  }
  printf("%llu\n", s);
}
