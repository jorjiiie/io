#pragma once

#include <chrono>
#include <iostream>
#include <string>

namespace timing {

struct timeit {
  using clock = std::chrono::steady_clock;

  explicit timeit(std::string name)
      : name_(std::move(name)), start_(clock::now()) {}

  ~timeit() {
    auto wall = clock::now() - start_;
    auto ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(wall).count();
    std::cerr << name_ << ": " << ms << " ms\n";
  }

  timeit(const timeit &) = delete;
  timeit &operator=(const timeit &) = delete;

private:
  std::string name_;
  clock::time_point start_;
};

} // namespace timing
