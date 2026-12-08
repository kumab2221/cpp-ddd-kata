#include "check.hpp"

int main() {
  int failedCases = 0;
  for (const auto& tc : kata::registry()) {
    const int before = kata::failures();
    try {
      tc.fn();
    } catch (const std::exception& e) {
      std::cerr << "  unexpected exception: " << e.what() << "\n";
      ++kata::failures();
    }
    const bool ok = kata::failures() == before;
    if (!ok) ++failedCases;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << tc.name << "\n";
  }
  std::cout << "\n" << (kata::registry().size() - failedCases) << "/"
            << kata::registry().size() << " passed\n";
  return failedCases == 0 ? 0 : 1;
}
