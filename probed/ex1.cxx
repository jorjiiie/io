#include <iostream>

#include "../src/timing.hxx"
#include "../src/trace.hxx"
using namespace std;

int main() {
  TRACE_ENABLE();
  {
    timing::timeit timing("ex1 probed");

    int n;
    cin >> n;
    uint64_t s = 0;
    for (int i = 0; i < n; i++) {
      TRACE_SCOPE_ARGS("io", "cin", i, 0);
      uint64_t a;
      cin >> a;
      s ^= a;
    }
    cout << s << endl;
  }
  TRACE_DUMP("probed/ex1.trace.json");
}
