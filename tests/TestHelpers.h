#pragma once

// Lightweight, zero-dependency test helper for DEAD AIR unit tests.
//
// Each test executable creates a TestContext, runs test functions with
// RUN_TEST, and returns ctx.exitCode() from main(). CTest marks any non-zero
// exit code as a test failure.

#include "deadair/Types.h"

#include <iostream>
#include <ostream>
#include <string>
#include <vector>

namespace deadair {

// Stream printers live only in the test helper so deadair_core never includes
// <iostream> or <ostream>.
inline std::ostream& operator<<(std::ostream& out, ResultCode code) {
    return out << toString(code);
}

inline std::ostream& operator<<(std::ostream& out, GamePhase phase) {
    return out << toString(phase);
}

namespace test {

struct TestContext {
    int testsRun = 0;
    int checksRun = 0;
    int failures = 0;

    void reportFailure(const char* file, int line, const std::string& detail) {
        ++failures;
        std::cerr << "FAIL " << file << ":" << line << " — " << detail << '\n';
    }

    int exitCode() const {
        if (testsRun == 0) {
            std::cerr << "FAIL: no tests were executed.\n";
            return 1;
        }
        if (failures > 0) {
            std::cerr << failures << " failure(s) across " << testsRun << " test(s) (" << checksRun
                      << " checks).\n";
            return 1;
        }
        std::cout << "PASS: " << testsRun << " test(s), " << checksRun << " checks.\n";
        return 0;
    }
};

inline std::string formatStringList(const std::vector<std::string>& items) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out += ", ";
        }
        out += '"';
        out += items[i];
        out += '"';
    }
    out += "]";
    return out;
}

template <typename Actual, typename Expected>
void checkEqual(TestContext& ctx, const char* file, int line, const char* actualExpr,
                const char* expectedExpr, const Actual& actual, const Expected& expected) {
    ++ctx.checksRun;
    if (!(actual == expected)) {
        ++ctx.failures;
        std::cerr << "FAIL " << file << ":" << line << " — expected (" << actualExpr << ") == ("
                  << expectedExpr << ")\n"
                  << "  actual:   " << actual << "\n"
                  << "  expected: " << expected << '\n';
    }
}

inline void checkStringVectorEqual(TestContext& ctx, const char* file, int line,
                                   const char* actualExpr, const std::vector<std::string>& actual,
                                   const std::vector<std::string>& expected) {
    ++ctx.checksRun;
    if (actual != expected) {
        ctx.reportFailure(file, line,
                          std::string("vector mismatch for ") + actualExpr +
                              "\n  actual:   " + formatStringList(actual) +
                              "\n  expected: " + formatStringList(expected));
    }
}

} // namespace test
} // namespace deadair

#define CHECK(ctx, expr)                                                                           \
    do {                                                                                           \
        ++(ctx).checksRun;                                                                         \
        if (!(expr)) {                                                                             \
            (ctx).reportFailure(__FILE__, __LINE__, std::string("check failed: ") + #expr);        \
        }                                                                                          \
    } while (false)

#define CHECK_EQ(ctx, actual, expected)                                                            \
    ::deadair::test::checkEqual((ctx), __FILE__, __LINE__, #actual, #expected, (actual), (expected))

#define CHECK_STR_CONTAINS(ctx, haystack, needle)                                                  \
    do {                                                                                           \
        ++(ctx).checksRun;                                                                         \
        const std::string deadairHaystack_ = (haystack);                                           \
        const std::string deadairNeedle_ = (needle);                                               \
        if (deadairHaystack_.find(deadairNeedle_) == std::string::npos) {                          \
            (ctx).reportFailure(__FILE__, __LINE__,                                                \
                                "expected string to contain \"" + deadairNeedle_ +                 \
                                    "\"\n  got: " + deadairHaystack_);                             \
        }                                                                                          \
    } while (false)

#define CHECK_VEC_EQ(ctx, actual, expected)                                                        \
    ::deadair::test::checkStringVectorEqual((ctx), __FILE__, __LINE__, #actual, (actual),          \
                                            (expected))

#define RUN_TEST(ctx, fn)                                                                          \
    do {                                                                                           \
        ++(ctx).testsRun;                                                                          \
        fn(ctx);                                                                                   \
    } while (false)
