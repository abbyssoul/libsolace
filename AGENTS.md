# Working on libsolace

Read [the C++ coding conventions](docs/coding_convention.md) before writing or reviewing C++ in this repository.
Apply them to library code, examples and tests. Keep changes local and keep the code buildable as C++17 through C++23.

- Follow the [library design principles](docs/coding_convention.md#library-design-principles). Prefer fixed-size
  storage for known counts. The application owns threads, process lifetime and logging destinations.
- Never allocate implicitly. Resource-owning types are move-only and are created by `make*` factories that take a
  `MemoryManager&` and return `Result<T, Error>`. Containers have a fixed capacity and never grow.
- Return expected failures as `Result` (`Ok`, `makeError`), and absence as `Optional` (`none`). Exceptions are
  only for contract violations, raised through the `assert*` helpers.
- Return outputs by value. Use an output parameter only for caller-owned storage, as a writable view or `T& dest`,
  and never as a pointer. All constants are `PascalCase`.
- Use east const and default to `auto const` for initialised locals. Use `mv`/`fwd` rather than
  `std::move`/`std::forward`. Use library views and containers rather than STL ones.
- Format with `.clang-format`: tabs, 120 columns, and the return type on its own line in top-level definitions.
  Keep format-only changes in a separate commit.
- Follow [CONTRIBUTING.md](CONTRIBUTING.md) for tests and checks: register new test files in `test/CMakeLists.txt`
  and run `make codecheck`.
