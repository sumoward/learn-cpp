#include <cstring>
#include <exception>
#include <iostream>

#include "check.hpp"

int main(int argc, char** argv) {
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int passed = 0;
    int failed = 0;
    for (const auto& test : check::registry()) {
        if (filter != nullptr && std::strstr(test.name, filter) == nullptr) {
            continue;
        }
        try {
            test.body();
            ++passed;
            std::cout << "  ok    " << test.name << '\n';
        } catch (const check::Failure& failure) {
            ++failed;
            std::cout << "  FAIL  " << test.name << "\n        " << failure.message << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "  FAIL  " << test.name << "\n        unexpected exception: " << error.what() << '\n';
        }
    }
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed == 0 && passed > 0 ? 0 : 1;
}
