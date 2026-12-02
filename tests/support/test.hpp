#pragma once

// Minimal dependency-free test harness (works without exceptions/RTTI, which
// are disabled project-wide to match the DS build).
//
//   TEST(name) { CHECK(a == b); CHECK_EQ(a, b); }
//   int main() { return stubn::test::run(); }   // provided by TEST_MAIN

#include <cstdio>
#include <string>
#include <vector>

namespace stubn::test {

struct Case {
    const char* name;
    void (*fn)();
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

inline int& failures() {
    static int n = 0;
    return n;
}

struct Registrar {
    Registrar(const char* name, void (*fn)()) { registry().push_back({name, fn}); }
};

inline void fail(const char* file, int line, const std::string& message) {
    ++failures();
    std::printf("  FAIL %s:%d: %s\n", file, line, message.c_str());
}

template <typename T>
std::string show(const T& v) {
    if constexpr (requires { std::to_string(v); }) {
        return std::to_string(v);
    } else if constexpr (requires { std::string(v); }) {
        return "\"" + std::string(v) + "\"";
    } else {
        return "<value>";
    }
}

inline int run() {
    int failedCases = 0;
    for (const Case& c : registry()) {
        int before = failures();
        c.fn();
        bool ok = failures() == before;
        if (!ok) ++failedCases;
        std::printf("%s %s\n", ok ? "[ ok ]" : "[FAIL]", c.name);
    }
    std::printf("%zu tests, %d failed\n", registry().size(), failedCases);
    return failedCases == 0 ? 0 : 1;
}

}  // namespace stubn::test

#define STUBN_CONCAT_(a, b) a##b
#define STUBN_CONCAT(a, b) STUBN_CONCAT_(a, b)

#define TEST(name)                                                                       \
    static void STUBN_CONCAT(test_, name)();                                             \
    static ::stubn::test::Registrar STUBN_CONCAT(registrar_, name)(#name, &STUBN_CONCAT(test_, name)); \
    static void STUBN_CONCAT(test_, name)()

#define CHECK(expr) \
    ((expr) ? (void)0 : ::stubn::test::fail(__FILE__, __LINE__, "CHECK(" #expr ")"))

#define CHECK_EQ(actual, expected)                                                           \
    do {                                                                                     \
        const auto& a_ = (actual);                                                           \
        const auto& e_ = (expected);                                                         \
        if (!(a_ == e_))                                                                     \
            ::stubn::test::fail(__FILE__, __LINE__,                                          \
                                #actual " == " #expected " (got " + ::stubn::test::show(a_) + \
                                    ", expected " + ::stubn::test::show(e_) + ")");          \
    } while (0)

#define TEST_MAIN() \
    int main() { return ::stubn::test::run(); }
