#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <functional>
#include <cmath>
#include <exception>
#include <type_traits>

namespace test {

struct TestCase {
    std::string name;
    std::function<void()> func;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

inline int& failures_counter() { static int f = 0; return f; }
inline int& checks_counter()   { static int c = 0; return c; }

struct Registrar {
    Registrar(const std::string& name, std::function<void()> fn) {
        registry().push_back({name, fn});
    }
};

inline int run_all() {
    int passed = 0, failed = 0;
    std::cout << "=== Night Tales - Test Runner ===\n\n";

    for (auto& t : registry()) {
        failures_counter() = 0;
        checks_counter() = 0;
        std::cout << "[ RUN  ] " << t.name << "\n";

        try {
            t.func();
        } catch (const std::exception& e) {
            std::cerr << "  [EXC] " << e.what() << "\n";
            failures_counter()++;
        } catch (...) {
            std::cerr << "  [EXC] Desconocida\n";
            failures_counter()++;
        }

        if (failures_counter() == 0) {
            std::cout << "[  OK  ] " << t.name
                      << " (" << checks_counter() << " checks)\n";
            passed++;
        } else {
            std::cout << "[ FALLA] " << t.name
                      << " (" << failures_counter() << " fallos)\n";
            failed++;
        }
    }

    std::cout << "\n===== " << passed << " OK, " << failed << " FALLOS =====\n";
    return (failed == 0) ? 0 : 1;
}

} // namespace test

// ---------- Macros ----------

#define TEST(name) \
    static void test_##name(); \
    static test::Registrar registrar_##name(#name, test_##name); \
    static void test_##name()

#define CHECK(cond) do { \
    test::checks_counter()++; \
    if (!(cond)) { \
        std::cerr << "  [FAIL] " << __FILE__ << ":" << __LINE__ \
                  << "  CHECK(" << #cond << ")\n"; \
        test::failures_counter()++; \
    } \
} while(0)

#define CHECK_EQ(a, b) do { \
    test::checks_counter()++; \
    auto _va = (a); auto _vb = (b); \
    using _C = std::common_type_t<decltype(_va), decltype(_vb)>; \
    if (_C(_va) != _C(_vb)) { \
        std::cerr << "  [FAIL] " << __FILE__ << ":" << __LINE__ \
                  << "  CHECK_EQ(" << #a << "=" << _va \
                  << ", " << #b << "=" << _vb << ")\n"; \
        test::failures_counter()++; \
    } \
} while(0)

#define CHECK_NEAR(a, b, eps) do { \
    test::checks_counter()++; \
    auto _va = (a); auto _vb = (b); auto _e = (eps); \
    if (std::abs(_va - _vb) > _e) { \
        std::cerr << "  [FAIL] " << __FILE__ << ":" << __LINE__ \
                  << "  CHECK_NEAR(" << #a << "=" << _va \
                  << ", " << #b << "=" << _vb \
                  << ", eps=" << _e << ")\n"; \
        test::failures_counter()++; \
    } \
} while(0)
