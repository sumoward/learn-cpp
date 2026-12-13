// Lesson 8: a sparse set keeps components packed in one array.
#include <iostream>
#include <string>

#include "ecs/sparse_set.hpp"

namespace {

void print(const ecs::SparseSet<std::string>& set, const char* heading) {
    std::cout << heading << "\n  dense:";
    for (const ecs::Entity e : set.entities()) {
        std::cout << ' ' << e.index;
    }
    std::cout << "\n  data: ";
    for (const auto& value : set.components()) {
        std::cout << ' ' << value;
    }
    std::cout << '\n';
}

}  // namespace

int main() {
    ecs::SparseSet<std::string> names;
    names.emplace(ecs::Entity{7, 0}, "seven");
    names.emplace(ecs::Entity{2, 0}, "two");
    names.emplace(ecs::Entity{9, 0}, "nine");
    names.emplace(ecs::Entity{4, 0}, "four");
    print(names, "after inserting 7, 2, 9, 4 (insertion order, no gaps):");

    names.remove(ecs::Entity{2, 0});
    print(names, "after removing 2 (the last element, 4, moved into the hole):");

    std::cout << "lookup 9: " << names.get(ecs::Entity{9, 0}) << '\n';
    std::cout << "contains 2: " << std::boolalpha << names.contains(ecs::Entity{2, 0}) << '\n';
    std::cout << "contains 9 with a newer generation: " << names.contains(ecs::Entity{9, 1}) << '\n';

    const auto data = names.components();
    std::cout << "the strings sit next to each other: element 1 is at element 0 + "
              << (&data[1] - &data[0]) << " (one std::string apart)\n";
    return 0;
}
