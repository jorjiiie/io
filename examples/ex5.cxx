#include <cstdint>
#include <iostream>
#include <string>

#include "../src/timing.hxx"

static inline uint64_t getint(const char *&p) {
  while (*p < '0')
    ++p;
  uint64_t x = 0;
  while (*p >= '0')
    x = x * 10 + (*p++ - '0');
  return x;
}

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  timing::timeit _("ex5: getline + getint");

  std::string line;
  std::getline(std::cin, line);
  const char *p = line.c_str();
  int n = getint(p);

  uint64_t s = 0;
  for (int i = 0; i < n; i++) {
    std::getline(std::cin, line);
    p = line.c_str();
    s ^= getint(p);
  }
  std::cout << s << "\n";
}
