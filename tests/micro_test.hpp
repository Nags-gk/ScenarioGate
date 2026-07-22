#pragma once
// Minimal, dependency-free test registry + assertion macros.
// Kept intentionally small: this project has no external deps at all,
// so tests don't pull one in just for assertions.
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace micro_test {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

inline int& failure_count() {
    static int c = 0;
    return c;
}

inline int run_all() {
    int passed = 0;
    for (auto& tc : registry()) {
        int before = failure_count();
        try {
            tc.fn();
        } catch (const std::exception& e) {
            std::cerr << "[FAIL] " << tc.name << " threw: " << e.what() << "\n";
            failure_count()++;
        }
        if (failure_count() == before) {
            std::cout << "[PASS] " << tc.name << "\n";
            passed++;
        }
    }
    std::cout << passed << "/" << registry().size() << " tests passed\n";
    return failure_count() == 0 ? 0 : 1;
}

} // namespace micro_test

#define TEST(name) \
    static void micro_test_fn_##name(); \
    static micro_test::Registrar micro_test_reg_##name(#name, micro_test_fn_##name); \
    static void micro_test_fn_##name()

#define CHECK(cond) \
    do { if (!(cond)) { \
        std::cerr << "  CHECK failed: " #cond " at " << __FILE__ << ":" << __LINE__ << "\n"; \
        micro_test::failure_count()++; \
    } } while (0)

#define CHECK_NEAR(a, b, eps) \
    do { if (std::fabs((a) - (b)) > (eps)) { \
        std::cerr << "  CHECK_NEAR failed: " #a " vs " #b " at " << __FILE__ << ":" << __LINE__ << "\n"; \
        micro_test::failure_count()++; \
    } } while (0)
