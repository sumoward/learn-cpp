// Lesson 1: values, references and const.
#include <iostream>
#include <string>
#include <vector>

struct Point {
    int x;
    int y;
};

// Takes a copy: changes stay inside the function.
void nudge_copy(Point p) { p.x += 100; }

// Takes a reference: an alias for the caller's object.
void nudge_ref(Point& p) { p.x += 100; }

// Takes a const reference: no copy, and the compiler forbids writes.
int sum(const std::vector<int>& numbers) {
    int total = 0;
    for (const int n : numbers) {
        total += n;
    }
    return total;
}

int main() {
    Point a{1, 2};
    Point b = a;  // a full copy, not a second name for the same object
    b.x = 50;
    std::cout << "a.x = " << a.x << ", b.x = " << b.x << "  (copying a struct copies its fields)\n";

    nudge_copy(a);
    std::cout << "after nudge_copy: a.x = " << a.x << '\n';
    nudge_ref(a);
    std::cout << "after nudge_ref:  a.x = " << a.x << '\n';

    Point& alias = a;  // a reference must be bound once and cannot be reseated
    alias.y = 7;
    std::cout << "alias.y = 7 changed a.y to " << a.y << '\n';

    Point* pointer = &a;  // C-style pointers still exist and can be null
    pointer->x = 0;
    std::cout << "through the pointer: a.x = " << a.x << '\n';

    std::string s1 = "hello";
    std::string s2 = s1;  // std::string is a value: this copies the characters
    s2 += ", world";
    std::cout << "s1 = \"" << s1 << "\", s2 = \"" << s2 << "\"\n";

    const std::vector<int> numbers{1, 2, 3, 4};
    std::cout << "sum by const reference = " << sum(numbers) << '\n';
    return 0;
}
