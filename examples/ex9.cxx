#include <chrono>
#include <iostream>
#include <thread>

using namespace std::literals::chrono_literals;

int main() {
  std::cout << "hi ";
  std::this_thread::sleep_for(3s);
  std::cout << "hi2 ";
  std::cout.flush();
  std::this_thread::sleep_for(3s);
  std::cout << "\n";
}
