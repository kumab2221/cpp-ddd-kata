#pragma once
// 依存ゼロの極小テストハーネス（GoogleTest導入の手間を10分枠に持ち込まないため）
#include <iostream>
#include <vector>

namespace kata {
struct TestCase {
  const char* name;
  void (*fn)();
};
inline std::vector<TestCase>& registry() {
  static std::vector<TestCase> r;
  return r;
}
inline int& failures() {
  static int f = 0;
  return f;
}
struct Registrar {
  Registrar(const char* n, void (*f)()) { registry().push_back({n, f}); }
};
}  // namespace kata

#define KATA_CAT2(a, b) a##b
#define KATA_CAT(a, b) KATA_CAT2(a, b)

#define TEST(name)                                                   \
  static void name();                                                \
  static kata::Registrar KATA_CAT(kata_reg_, name)(#name, &name);    \
  static void name()

#define CHECK(expr)                                                           \
  do {                                                                        \
    if (!(expr)) {                                                            \
      std::cerr << "  " << __FILE__ << ":" << __LINE__ << "  CHECK(" #expr ")\n"; \
      ++kata::failures();                                                     \
    }                                                                         \
  } while (0)

#define CHECK_THROWS_AS(expr, ExType)                                        \
  do {                                                                       \
    bool kata_caught = false;                                                \
    try {                                                                    \
      (void)(expr);                                                          \
    } catch (const ExType&) {                                                \
      kata_caught = true;                                                    \
    } catch (...) {                                                          \
    }                                                                        \
    if (!kata_caught) {                                                      \
      std::cerr << "  " << __FILE__ << ":" << __LINE__                       \
                << "  expected " #ExType " from: " #expr "\n";               \
      ++kata::failures();                                                    \
    }                                                                        \
  } while (0)
