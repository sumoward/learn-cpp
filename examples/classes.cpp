// Lesson 2: classes, invariants and operator overloading.
#include <compare>
#include <iostream>
#include <numeric>
#include <ostream>
#include <stdexcept>

// A fraction that is always stored in lowest terms with a positive
// denominator. The constructor establishes that invariant and every
// operation keeps it, because the fields are private.
class Fraction {
public:
    constexpr Fraction(long numerator, long denominator = 1) : num_(numerator), den_(denominator) {
        if (den_ == 0) {
            throw std::invalid_argument("zero denominator");
        }
        if (den_ < 0) {
            num_ = -num_;
            den_ = -den_;
        }
        const long divisor = std::gcd(num_, den_);
        num_ /= divisor;
        den_ /= divisor;
    }

    [[nodiscard]] constexpr long numerator() const noexcept { return num_; }
    [[nodiscard]] constexpr long denominator() const noexcept { return den_; }

    friend constexpr Fraction operator+(Fraction a, Fraction b) {
        return {a.num_ * b.den_ + b.num_ * a.den_, a.den_ * b.den_};
    }
    friend constexpr Fraction operator*(Fraction a, Fraction b) { return {a.num_ * b.num_, a.den_ * b.den_}; }

    // Defaulted == compares fields. Lowest terms makes that correct.
    friend constexpr bool operator==(const Fraction&, const Fraction&) = default;
    friend constexpr std::strong_ordering operator<=>(const Fraction& a, const Fraction& b) {
        return a.num_ * b.den_ <=> b.num_ * a.den_;
    }

    friend std::ostream& operator<<(std::ostream& out, const Fraction& f) {
        return out << f.num_ << '/' << f.den_;
    }

private:
    long num_;
    long den_;
};

// Evaluated by the compiler: a wrong answer fails the build.
static_assert(Fraction(1, 2) + Fraction(1, 3) == Fraction(5, 6));
static_assert(Fraction(2, -4) == Fraction(-1, 2));

int main() {
    const Fraction half(1, 2);
    const Fraction third(1, 3);
    std::cout << half << " + " << third << " = " << half + third << '\n';
    std::cout << half << " * " << third << " = " << half * third << '\n';
    std::cout << "6/8 is stored as " << Fraction(6, 8) << '\n';
    std::cout << "half > third: " << std::boolalpha << (half > third) << '\n';
    std::cout << "half + 1 (implicit conversion from long) = " << half + 1 << '\n';
    try {
        const Fraction broken(1, 0);
        std::cout << broken << '\n';
    } catch (const std::invalid_argument& error) {
        std::cout << "Fraction(1, 0) threw: " << error.what() << '\n';
    }
    return 0;
}
