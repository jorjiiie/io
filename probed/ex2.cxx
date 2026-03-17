#include <iostream>

#include "../src/timing.hxx"
#include "../src/trace.hxx"
using namespace std;

int main() {
  TRACE_ENABLE();
  {
    std::ios::sync_with_stdio(false);
    cin.tie(nullptr);
    timing::timeit _("ex2 probed");

    int n;
    cin >> n;
    uint64_t s = 0;
    for (int i = 0; i < n; i++) {
      TRACE_SCOPE_ARGS("io", "cin", i, 0);
      uint64_t x;
      cin >> x;
      s ^= x;
    }
    cout << s << endl;
  }
  TRACE_DUMP("probed/ex2.trace.json");
}
