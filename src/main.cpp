// A terminal fireworks show driven by a tiny entity component system.
// Run with --help for options.

#include <charconv>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>

#include "fireworks/fireworks.hpp"

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#define LEARN_CPP_HAS_ISATTY 1
#endif

namespace {

volatile std::sig_atomic_t stop_requested = 0;

extern "C" void on_interrupt(int /*signal*/) { stop_requested = 1; }

bool stdout_is_terminal() {
#ifdef LEARN_CPP_HAS_ISATTY
    return isatty(STDOUT_FILENO) != 0;
#else
    return false;
#endif
}

// RAII: the constructor hides the cursor and the destructor shows it
// again. The destructor runs however main() leaves this scope: normal
// return, early return or exception. Ctrl-C only sets a flag, so the
// loop ends normally and the destructor still runs.
class TerminalGuard {
public:
    explicit TerminalGuard(bool active) : active_(active) {
        if (active_) {
            std::cout << "\x1b[?25l\x1b[2J" << std::flush;
        }
    }
    TerminalGuard(const TerminalGuard&) = delete;
    TerminalGuard& operator=(const TerminalGuard&) = delete;
    ~TerminalGuard() {
        if (active_) {
            std::cout << "\x1b[0m\x1b[?25h" << std::flush;
        }
    }

private:
    bool active_;
};

struct Options {
    fireworks::Config config;
    long frames = 120;
    int fps = 15;
    bool animate = true;
    bool colour = true;
    bool help = false;
};

template <typename Int>
std::optional<Int> parse_number(std::string_view text) {
    Int value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

void print_usage(std::ostream& out) {
    out << "usage: fireworks [--frames N] [--seed N] [--fps N] [--width N] [--height N]\n"
           "                 [--plain] [--no-colour] [--help]\n"
           "\n"
           "  --frames N   number of simulation ticks to run (default 120)\n"
           "  --seed N     random seed; the same seed gives the same show (default 2026)\n"
           "  --fps N      frames per second when animating (default 15)\n"
           "  --width N    canvas width in columns, 10-200 (default 60)\n"
           "  --height N   canvas height in rows, 5-100 (default 20)\n"
           "  --plain      print the final frame only, without animation\n"
           "  --no-colour  disable ANSI colours\n";
}

std::optional<Options> parse(std::span<char*> args) {
    Options options;
    options.animate = stdout_is_terminal();
    options.colour = options.animate;
    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        auto next = [&]() -> std::optional<std::string_view> {
            if (i + 1 >= args.size()) {
                return std::nullopt;
            }
            return std::string_view(args[++i]);
        };
        auto number = [&]<typename Int>(Int& target, Int lo, Int hi) {
            const auto text = next();
            const auto value = text ? parse_number<Int>(*text) : std::nullopt;
            if (!value || *value < lo || *value > hi) {
                std::cerr << "fireworks: " << arg << " needs a number from " << lo << " to " << hi << '\n';
                return false;
            }
            target = *value;
            return true;
        };
        bool ok = true;
        if (arg == "--frames") {
            ok = number(options.frames, 0L, 1'000'000L);
        } else if (arg == "--seed") {
            ok = number(options.config.seed, std::uint64_t{0}, std::numeric_limits<std::uint64_t>::max());
        } else if (arg == "--fps") {
            ok = number(options.fps, 1, 120);
        } else if (arg == "--width") {
            ok = number(options.config.width, 10, 200);
        } else if (arg == "--height") {
            ok = number(options.config.height, 5, 100);
        } else if (arg == "--plain") {
            options.animate = false;
        } else if (arg == "--no-colour" || arg == "--no-color") {
            options.colour = false;
        } else if (arg == "--help" || arg == "-h") {
            options.help = true;
        } else {
            std::cerr << "fireworks: unknown option " << arg << '\n';
            ok = false;
        }
        if (!ok) {
            return std::nullopt;
        }
    }
    return options;
}

}  // namespace

int main(int argc, char** argv) {
    const auto options = parse(std::span<char*>(argv, static_cast<std::size_t>(argc)));
    if (!options) {
        print_usage(std::cerr);
        return 2;
    }
    if (options->help) {
        print_usage(std::cout);
        return 0;
    }

    std::signal(SIGINT, on_interrupt);
    fireworks::Show show(options->config);
    const auto frame_time = std::chrono::milliseconds(1000 / options->fps);
    {
        const TerminalGuard guard(options->animate);
        while (show.tick() < options->frames && stop_requested == 0) {
            show.step();
            if (options->animate) {
                std::cout << "\x1b[H" << show.frame(options->colour) << std::flush;
                std::this_thread::sleep_for(frame_time);
            }
        }
    }
    if (!options->animate) {
        std::cout << show.frame(options->colour);
    }

    const auto& stats = show.stats();
    std::cout << "ticks " << show.tick() << ", rockets " << stats.rockets_launched << ", sparks "
              << stats.sparks_created << ", destroyed " << stats.entities_destroyed << ", alive "
              << show.registry().alive_count() << '\n';
    return 0;
}
