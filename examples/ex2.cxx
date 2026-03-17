#include <iostream>

#include "../src/timing.hxx"
using namespace std;

int main() {
  std::ios::sync_with_stdio(false);
  cin.tie(nullptr);

  timing::timeit _("ex2: cin, sync_with_stdio(false)");

  int n;
  cin >> n;
  uint64_t s = 0;
  for (int i = 0; i < n; i++) {
    uint64_t x;
    cin >> x;
    s ^= x;
  }
  cout << s << endl;
}
