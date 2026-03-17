#include <cstdint>
#include <iostream>
#include <string>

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
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    timing::timeit _("ex5 probed");

    std::string line;
    std::getline(std::cin, line);
    const char *p = line.c_str();
    int n = getint(p);

    uint64_t s = 0;
    for (int i = 0; i < n; i++) {
      TRACE_SCOPE_ARGS("io", "getline+getint", i, 0);
      std::getline(std::cin, line);
      p = line.c_str();
      s ^= getint(p);
    }
    std::cout << s << "\n";
  }
  TRACE_DUMP("probed/ex5.trace.json");
}
