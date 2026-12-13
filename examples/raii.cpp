// Lesson 3: RAII. Resources are owned by objects; destructors release them.
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

// Prints when it is born and when it dies, so you can watch scope rules.
class Noisy {
public:
    explicit Noisy(std::string name) : name_(std::move(name)) { std::cout << "  construct " << name_ << '\n'; }
    Noisy(const Noisy&) = delete;
    Noisy& operator=(const Noisy&) = delete;
    ~Noisy() { std::cout << "  destroy   " << name_ << '\n'; }

private:
    std::string name_;
};

// A C FILE* wrapped so that fclose can never be forgotten. Compare with
// the goto-cleanup pattern in C, try-with-resources in Java and `with`
// in Python: here the cleanup is attached to the type, not the call site.
class TempFile {
public:
    TempFile() : file_(std::tmpfile()) {
        if (file_ == nullptr) {
            throw std::runtime_error("tmpfile failed");
        }
    }
    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;
    ~TempFile() {
        std::fclose(file_);
        std::cout << "  fclose called by ~TempFile\n";
    }

    void write(const std::string& text) { std::fputs(text.c_str(), file_); }
    [[nodiscard]] long size() { return std::ftell(file_); }

private:
    std::FILE* file_;
};

void might_throw(bool fail) {
    const Noisy guard("guard inside might_throw");
    if (fail) {
        throw std::runtime_error("something went wrong");
    }
}

int main() {
    std::cout << "1. Scopes end in reverse order of construction:\n";
    {
        const Noisy outer("outer");
        const Noisy inner("inner");
    }

    std::cout << "2. Destructors run while an exception unwinds the stack:\n";
    try {
        might_throw(true);
    } catch (const std::exception& error) {
        std::cout << "  caught: " << error.what() << '\n';
    }

    std::cout << "3. A class that owns a C resource:\n";
    {
        TempFile file;
        file.write("hello, RAII\n");
        std::cout << "  wrote " << file.size() << " bytes\n";
    }

    std::cout << "4. The same idea with unique_ptr and a custom deleter:\n";
    {
        const std::unique_ptr<std::FILE, int (*)(std::FILE*)> file(std::tmpfile(), &std::fclose);
        std::fputs("no destructor to write by hand\n", file.get());
        std::cout << "  wrote " << std::ftell(file.get()) << " bytes\n";
    }
    std::cout << "done\n";
    return 0;
}
