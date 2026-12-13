#pragma once

// A deliberately small test harness, so the project has no dependencies.
// TEST(name) defines a function and registers it before main() runs,
// using a static object whose constructor does the registration.

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace check {

struct Failure {
    std::string message;
};

struct TestCase {
    const char* name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> body) { registry().push_back({name, std::move(body)}); }
};

template <typename A, typename B>
void equal(const A& actual, const B& expected, const char* actual_text, const char* expected_text, const char* file,
           int line) {
    if (!(actual == expected)) {
        std::ostringstream out;
        out << file << ':' << line << ": CHECK_EQ(" << actual_text << ", " << expected_text << ")";
        if constexpr (requires(std::ostream& os) { os << actual << expected; }) {
            out << " got " << actual << ", expected " << expected;
        }
        throw Failure{out.str()};
    }
}

}  // namespace check

#define CHECK_CONCAT_INNER(a, b) a##b
#define CHECK_CONCAT(a, b) CHECK_CONCAT_INNER(a, b)

#define TEST(name)                                                                       \
    static void name();                                                                  \
    static const check::Registrar CHECK_CONCAT(name, _registrar){#name, &name};          \
    static void name()

#define CHECK(...)                                                                                     \
    do {                                                                                              \
        if (!(__VA_ARGS__)) {                                                                         \
            throw check::Failure{std::string(__FILE__) + ':' + std::to_string(__LINE__) +            \
                                 ": CHECK(" #__VA_ARGS__ ")"};                                       \
        }                                                                                             \
    } while (false)

#define CHECK_EQ(actual, expected) check::equal((actual), (expected), #actual, #expected, __FILE__, __LINE__)

#define CHECK_THROWS(expression, exception_type)                                                      \
    do {                                                                                              \
        bool thrown = false;                                                                          \
        try {                                                                                         \
            static_cast<void>(expression);                                                            \
        } catch (const exception_type&) {                                                             \
            thrown = true;                                                                            \
        }                                                                                             \
        if (!thrown) {                                                                                \
            throw check::Failure{std::string(__FILE__) + ':' + std::to_string(__LINE__) +            \
                                 ": expected " #exception_type " from " #expression};                 \
        }                                                                                             \
    } while (false)
