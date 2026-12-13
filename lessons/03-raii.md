# 3. RAII: destructors do the cleanup

Run `./build/examples/raii` and open [raii.cpp](../examples/raii.cpp).
In part 1, why is `inner` destroyed before `outer`? In part 2, who
printed "destroy guard inside might_throw" before the exception was
caught?

**RAII** (resource acquisition is initialization) is the single most
important C++ idea. A resource (memory, a file, a lock, a terminal mode)
is owned by an object. The constructor acquires it; the destructor
(`~TempFile()`) releases it. Destructors run automatically, at a known
point: when the owning object goes out of scope, in reverse order of
construction, including while an exception unwinds the stack.

Compare the ways you have released a resource before:

| Language | How cleanup happens |
| --- | --- |
| C | You call `fclose` on every path, often with `goto cleanup` |
| Java | `try`-with-resources, or a finalizer that runs at some later time |
| Python / Ruby | `with open(...)` / `File.open { }`, plus the garbage collector |
| JavaScript | `finally`, or nothing: the GC frees memory, not files |
| C++ | The destructor of the owning object, every time, no call site needed |

In Java and Python you have to remember the `with` at the place you use
the file. In C++ the cleanup belongs to the type, so it can't be
forgotten. `std::unique_ptr` with a custom deleter (part 4) gives you
the same thing without writing a class.

The fireworks program uses this for the terminal.
[`TerminalGuard`](../src/main.cpp) hides the cursor in its constructor
and restores the cursor and colours in its destructor. However `main`
ends, by returning normally or with an exception from a bad option, your
terminal is left as it was.

**Try it:** In part 3, add `throw std::runtime_error("oops");` after
`file.write(...)` and wrap the block in `try`/`catch`. Does
"fclose called" still print? Then delete the `Noisy(const Noisy&) = delete;`
line and add `Noisy copy = outer;` in part 1. How many "destroy outer"
lines appear, and why would that be a bug if `Noisy` owned a file?
