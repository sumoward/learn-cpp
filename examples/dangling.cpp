// Lesson 10 (part two): a dangling reference after a vector reallocates.
// Run normally for the safe version. With --bug, the program reads
// through a reference to memory the vector already freed. That is
// undefined behaviour; the asan build reports heap-use-after-free.
#include <cstring>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    const bool bug = argc > 1 && std::strcmp(argv[1], "--bug") == 0;

    std::vector<int> scores;
    scores.reserve(4);
    for (int i = 1; i <= 4; ++i) {
        scores.push_back(i * 10);
    }

    if (bug) {
        const int& first = scores[0];  // a reference into the vector's buffer
        scores.push_back(50);          // size > capacity: new buffer, old one freed
        std::cout << "first = " << first << '\n';  // reads freed memory
    } else {
        const std::size_t first = 0;  // keep an index, not a reference
        scores.push_back(50);
        std::cout << "first = " << scores[first] << '\n';
    }
    std::cout << "size " << scores.size() << ", capacity " << scores.capacity() << '\n';
    return 0;
}
