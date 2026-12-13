// Lesson 4: copy, move, unique_ptr, shared_ptr and weak_ptr.
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Texture {
    std::string name;
    explicit Texture(std::string n) : name(std::move(n)) { std::cout << "  load " << name << '\n'; }
    ~Texture() { std::cout << "  free " << name << '\n'; }
};

std::unique_ptr<Texture> load(const std::string& name) { return std::make_unique<Texture>(name); }

int main() {
    std::cout << "1. Copy versus move of a vector:\n";
    std::vector<int> big(1'000'000, 7);
    const int* buffer = big.data();
    std::vector<int> copy = big;              // allocates and copies a million ints
    std::vector<int> moved = std::move(big);  // steals the buffer: no allocation
    std::cout << "  copy has its own buffer:      " << std::boolalpha << (copy.data() != buffer) << '\n';
    std::cout << "  moved took the same buffer:   " << (moved.data() == buffer) << '\n';
    std::cout << "  the moved-from vector is now empty: " << big.empty() << '\n';

    std::cout << "2. unique_ptr: exactly one owner\n";
    std::unique_ptr<Texture> owner = load("grass.png");
    // std::unique_ptr<Texture> second = owner;   // does not compile: copying is deleted
    std::unique_ptr<Texture> new_owner = std::move(owner);
    std::cout << "  owner is null after the move: " << (owner == nullptr) << '\n';
    new_owner.reset();  // frees now, rather than at end of scope

    std::cout << "3. shared_ptr: reference counted, like a Java or Python reference\n";
    std::weak_ptr<Texture> observer;
    {
        auto shared = std::make_shared<Texture>("sky.png");
        auto another = shared;
        observer = shared;
        std::cout << "  use_count = " << shared.use_count() << '\n';
    }
    std::cout << "  weak_ptr sees it expired: " << observer.expired() << '\n';

    std::cout << "4. Containers of unique_ptr move their elements:\n";
    std::vector<std::unique_ptr<Texture>> textures;
    textures.push_back(load("a.png"));
    textures.push_back(load("b.png"));
    std::cout << "  leaving main frees the rest\n";
    return 0;
}
