#include <iostream>

#include "../src/timing.hxx"
using namespace std;

int main() {
  timing::timeit timing("ex1");

  int n;
  cin >> n;
  uint64_t s = 0;
  for (int i = 0; i < n; i++) {
    uint64_t a;
    cin >> a;
    s ^= a;
  }
  cout << s << endl;
}
