// Lesson 6: the standard library: containers, algorithms, lambdas, ranges.
#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <numeric>
#include <ranges>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

int main() {
    const std::string text = "the quick brown fox jumps over the lazy dog the end";

    std::vector<std::string> words;
    std::istringstream stream(text);
    for (std::string word; stream >> word;) {
        words.push_back(word);
    }
    std::cout << words.size() << " words, capacity " << words.capacity() << '\n';

    // A hash map, like a JavaScript object, Java HashMap or Python dict.
    std::unordered_map<std::string, int> counts;
    for (const auto& word : words) {
        ++counts[word];  // operator[] inserts a zero the first time
    }
    std::cout << "\"the\" appears " << counts["the"] << " times\n";

    // A sorted map: a balanced tree, iterated in key order.
    const std::map<std::string, int> sorted(counts.begin(), counts.end());
    std::cout << "first key alphabetically: " << sorted.begin()->first << '\n';

    // Algorithms take ranges; lambdas say what to do.
    std::vector<std::string> by_length = words;
    std::ranges::sort(by_length, [](const auto& a, const auto& b) {
        return a.size() != b.size() ? a.size() > b.size() : a < b;
    });
    std::cout << "longest word: " << by_length.front() << '\n';

    const auto total = std::accumulate(words.begin(), words.end(), std::size_t{0},
                                       [](std::size_t sum, const std::string& w) { return sum + w.size(); });
    std::cout << "total letters: " << total << '\n';

    // A lambda that captures a local by reference.
    std::size_t threshold = 4;
    const auto long_words = std::ranges::count_if(words, [&threshold](const auto& w) { return w.size() > threshold; });
    std::cout << "words longer than " << threshold << ": " << long_words << '\n';

    // Views are lazy, like a Java Stream or a Python generator: nothing
    // is copied until the loop pulls values through the pipeline.
    std::cout << "first three words over 3 letters, upper-cased:";
    auto pipeline = words | std::views::filter([](const auto& w) { return w.size() > 3; }) |
                    std::views::transform([](std::string w) {
                        std::ranges::transform(w, w.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
                        return w;
                    }) |
                    std::views::take(3);
    for (const auto& w : pipeline) {
        std::cout << ' ' << w;
    }
    std::cout << '\n';

    std::vector<int> squares(10);
    std::iota(squares.begin(), squares.end(), 1);
    std::ranges::transform(squares, squares.begin(), [](int n) { return n * n; });
    std::cout << "squares:";
    for (const int s : squares) {
        std::cout << ' ' << s;
    }
    std::cout << '\n';
    return 0;
}
