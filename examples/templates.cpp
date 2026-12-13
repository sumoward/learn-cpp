// Lesson 5: templates, concepts and compile-time code.
#include <array>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <optional>
#include <string>
#include <type_traits>

// A concept names a requirement. Calling largest() with a type that has
// no operator< fails with a message about the concept, not a page of
// errors from inside the function.
template <typename T>
concept Ordered = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
};

template <Ordered T>
const T& largest(const T& a, const T& b) {
    return a < b ? b : a;
}

// A class template with a type parameter and a value parameter. Each
// Stack<T, N> is a distinct type with its storage inline: no heap.
template <typename T, std::size_t Capacity>
class Stack {
public:
    bool push(T value) {
        if (size_ == Capacity) {
            return false;
        }
        items_[size_++] = std::move(value);
        return true;
    }

    std::optional<T> pop() {
        if (size_ == 0) {
            return std::nullopt;
        }
        return std::move(items_[--size_]);
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }

private:
    std::array<T, Capacity> items_{};
    std::size_t size_ = 0;
};

// if constexpr discards the branches that do not apply to T, so each
// instantiation contains only one of them.
template <typename T>
std::string describe(const T& value) {
    if constexpr (std::is_integral_v<T>) {
        return "integer " + std::to_string(value);
    } else if constexpr (std::is_floating_point_v<T>) {
        return "floating point " + std::to_string(value);
    } else {
        return "something else: " + std::string(value);
    }
}

constexpr unsigned long long factorial(unsigned n) { return n <= 1 ? 1 : n * factorial(n - 1); }

// Variadic template: a fold expression adds any number of arguments.
template <typename... Ts>
constexpr auto sum(Ts... values) {
    return (values + ... + 0);
}

static_assert(factorial(10) == 3'628'800);
static_assert(sum(1, 2, 3, 4) == 10);
static_assert(sizeof(Stack<char, 16>) <= 16 + sizeof(std::size_t));

int main() {
    std::cout << "largest(3, 7) = " << largest(3, 7) << '\n';
    std::cout << "largest(\"pear\", \"apple\") = " << largest(std::string("pear"), std::string("apple")) << '\n';
    // largest(std::cout, std::cout);  // error: std::ostream does not satisfy Ordered

    Stack<int, 3> stack;
    for (int i = 1; i <= 4; ++i) {
        std::cout << "push " << i << ": " << (stack.push(i) ? "ok" : "full") << '\n';
    }
    while (const auto top = stack.pop()) {
        std::cout << "pop " << *top << '\n';
    }

    std::cout << describe(42) << '\n' << describe(2.5) << '\n' << describe("text") << '\n';
    std::cout << "factorial(20) computed at compile time: " << std::integral_constant<unsigned long long, factorial(20)>::value << '\n';
    std::cout << "sum(1, 2.5, 3) = " << sum(1, 2.5, 3) << '\n';
    return 0;
}
