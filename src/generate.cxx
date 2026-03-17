#include <filesystem>
#include <fstream>
#include <random>

#include "generate.hxx"

namespace generate {

namespace fs = std::filesystem;

template <class Out> void generate_ex1(Out &os) {
  int n = 10'000'000;

  std::mt19937 rng(67);
  std::uniform_int_distribution<uint64_t> dist(0);
  uint64_t x = 0;
  os << n << "\n";
  for (int i = 0; i < n; i++) {
    uint64_t y = dist(rng);
    os << y << "\n";
    x ^= y;
  }
  std::cerr << "xor should be " << x << "\n";
}

void go(fs::path root) {
  auto path = root / "input.txt";
  std::ofstream ofs(path);
  if (!ofs)
    throw std::runtime_error("cannot open " + path.string());
  generate_ex1(ofs);
}

cmd::Command command = cmd::basic(
    "generate input", [](fs::path root) { go(std::move(root)); },
    cmd::parse_as<fs::path>(cmd::opt<std::string>("path", "output root", ".")));
} // namespace generate
