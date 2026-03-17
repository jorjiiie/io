#include <cstdint>
#include <cstdio>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../src/timing.hxx"
#include "../src/trace.hxx"

static inline uint64_t getint(const char *&p) {
  while (*p < '0') ++p;
  uint64_t x = 0;
  while (*p >= '0') x = x * 10 + (*p++ - '0');
  return x;
}

int main() {
  TRACE_ENABLE();
  {
    timing::timeit _("ex6 probed");

    struct stat st;
    fstat(STDIN_FILENO, &st);
    auto *data = (const char *)mmap(nullptr, st.st_size, PROT_READ,
                                     MAP_PRIVATE, STDIN_FILENO, 0);
    madvise((void *)data, st.st_size, MADV_SEQUENTIAL);

    const char *p = data;
    int n = getint(p);
    uint64_t s = 0;
    for (int i = 0; i < n; i++) {
      TRACE_SCOPE_ARGS("io", "getint", i, 0);
      s ^= getint(p);
    }
    printf("%llu\n", s);

    munmap((void *)data, st.st_size);
  }
  TRACE_DUMP("probed/ex6.trace.json");
}
