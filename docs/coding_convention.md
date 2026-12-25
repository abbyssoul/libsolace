# C++ coding conventions

libSolace is the foundation library for several downstream projects, such as
[libstyxe](https://github.com/abbyssoul/libstyxe). Its design goals determine most of the rules below:

- **Explicit memory allocation.** Nothing allocates behind the caller's back. Containers have a fixed
  capacity set at creation and never grow. Memory comes from a `MemoryManager` that the caller can see.
- **Errors are values.** Expected failures return `Result<T, Error>`. Values that may be absent are
  `Optional<T>`. Both are modelled on Rust.
- **Views over copies.** Borrowed data is passed as `MemoryView`, `MutableMemoryView`, `StringView` or
  `ArrayView<T>`. Copying a view never copies the data.
- **Few standard library dependencies.** The library uses only a handful of standard headers and
  provides its own minimal utilities instead.

The code must build as C++17 and as C++23. [compile_flags.cmake](../cmake/compile_flags.cmake) defaults
`CMAKE_CXX_STANDARD` to 17, and CI also builds with Conan's `compiler.cppstd=23`. Avoid facilities that newer
standards remove, such as `std::result_of`: use `std::invoke_result_t`.
Older code doesn't always follow these rules. Write new and changed code to these conventions, and don't
restyle code you aren't otherwise changing.

## Library design principles

The calling application (the driver) owns resources and process policy. Reusable code must work on
embedded targets where there may be no console or process to exit.

1. **Make memory use explicit.** Borrow caller storage or take a memory manager for allocation.
   Use `Solace::Array<T>` for a fixed element count, even when the count is known only at run time.
   If only the upper bound is known, use a fixed-capacity container such as `Solace::Vector<T>`
   and report exhaustion. Never grow storage implicitly.
2. **Let the driver own threads.** Never spawn private workers. Run on caller threads or accept a
   driver-supplied thread factory or, preferably, a fixed-size pool. The driver sets the limit through
   configuration or the command line and controls creation, shutdown and joining. Stay within that
   budget even under load.
3. **Return control to the driver.** Only the application decides when to start or exit. Report errors
   and requests to stop through a result or callback. Never call `exit`, `_Exit`, `quick_exit`, `abort`,
   `std::terminate` or an equivalent from library code.
4. **Let the driver choose where output goes.** Send diagnostics through a logging interface supplied
   by the driver. Stay silent without one. Treat direct prints (`printf`, `std::cout`, `std::cerr`,
   `std::clog` and similar) as leftover debugging. Return formatted data or write it to a destination
   the caller provides.

Keep allocation visible even when constructing diagnostics or converting a value to a string.

## Formatting

[`.clang-format`](../.clang-format) is the authority on layout. Run it on the code you change. Put
format-only changes in a separate commit from behavioural changes. Key rules:

- Indent with **tabs**, displayed as 4 columns. Many older files still indent with spaces, and those
  lines are converted when the file is reformatted.
- Keep lines within **120 columns**. `cpplint` enforces this through [CPPLINT.cfg](../CPPLINT.cfg).
- Attach opening braces to the preceding line (`class X {`, `if (c) {`, `} else {`). Don't indent
  namespace contents.
- Pointer and reference symbols attach to the type: `T* p`, `T const& r`, `T&& rhs`.
- When **declaring or defining** an operator, put a space between the operator and its parameter list:
  `Vector& operator= (Vector&& rhs) noexcept`, `bool operator== (MemoryView const& lhs, …)`,
  `Iterator& operator++ ()`. `.clang-format` sets `SpaceBeforeParensOptions.AfterOverloadedOperator` for
  this. Older clang-format releases remove the space, so restore it if a reformat drops it.
- Put `template <typename T>` on its own line.
- In top-level function *definitions*, put the return type on its own line, both in `.cpp` files and for
  free functions in headers:

  ```cpp
  Result<void, Error>
  ByteReader::limit(size_type newLimit) noexcept {
  	if (capacity() < newLimit) {
  		return makeError(SystemErrors::Overflow, "ByteReader::limit()");
  	}

  	_limit = newLimit;

  	return Ok();
  }
  ```

- In-class member definitions keep the return type on the same line. Write trivial accessors on one line:
  `constexpr size_type size() const noexcept { return _size; }`.
- Put constructor initialiser lists on separate lines with leading commas. Use brace initialisation:

  ```cpp
  constexpr Vector(Vector<T>&& rhs) noexcept
  	: _buffer{mv(rhs._buffer)}
  	, _nextInsertPosition{exchange(rhs._nextInsertPosition, 0)}
  {}
  ```

- Always brace the bodies of `if`, `for` and `while`, even single statements.
- **Separate a `return` from the code above it with a blank line**, unless it is the only statement in
  the block. This makes every exit point easy to see. An early-return guard such as
  `if (!x) { return x.moveError(); }` counts as a single-statement block.
- Separate top-level declarations and definitions with one or two blank lines. Never use more than two.

## Files and headers

- File names are `lowerCamelCase`. Public headers go in `include/solace/<name>.hpp`, with sub-areas in
  subdirectories (`hashing/`, `traits/`, `details/`). Implementations go in `src/<name>.cpp`. Tests go in
  `test/test_<name>.cpp`.
- Every file starts with the Apache-2.0 license block (`Copyright <year> Ivan Ryabov`), followed by the
  Doxygen banner:

  ```cpp
  /*******************************************************************************
   * libSolace: ByteBuffer
   *	@file		solace/byteBuffer.hpp
   *	@brief		Fixed size byte buffer
   ******************************************************************************/
  ```

- Headers use **both** `#pragma once` and an include guard named `SOLACE_<BASENAME>_HPP`, where
  `<BASENAME>` is the upper-cased file name. A header in a subdirectory keeps the guard style used by its
  neighbours. The file ends with `}  // End of namespace Solace` and `#endif  // SOLACE_<BASENAME>_HPP`.
  Every `#endif` has a comment naming its condition.
- Includes:
  - Use `"solace/…"` with quotes for library headers, listed first, then `<…>` system headers.
  - In a `.cpp` file, include the file's own header first.
  - A header must compile on its own. Include what it uses and forward-declare where that breaks a cycle,
    for example `Result<Lock, class Error> lock();` in [memoryView.hpp](../include/solace/memoryView.hpp).
  - Add a short trailing comment when the reason for an include isn't obvious, such as
    `#include <cstring>  // memmove`.
- All public code lives in `namespace Solace`. Implementation details go in `namespace details` or
  `namespace _` in headers and in `namespace /* anonymous */ { … }  // anonymous namespace` in `.cpp`
  files. A `.cpp` file may start with `using namespace Solace;`. A header must never contain `using namespace`.

## Naming

| Kind | Style | Examples |
| --- | --- | --- |
| Types, type aliases, enums | `PascalCase` (nouns) | `MemoryView`, `ByteReader`, `SystemErrors` |
| Namespace | `PascalCase` | `Solace` |
| Functions and methods | `lowerCamelCase`, usually verbs | `allocate()`, `readLE()`, `slice()` |
| Boolean queries | `isX()` / `hasX()`, or a plain adjective for state | `isLocked()`, `isSome()`, `empty()`, `full()` |
| Getters | the noun, no `get` prefix | `size()`, `capacity()`, `position()` |
| Setters | an overload of the getter | `position(size_type newPosition)` |
| Factories | `makeX(...)`, `makeXOf(...)` | `makeVector`, `makeArray`, `makeVectorOf` |
| Wrapping or view helpers | verb or view name | `wrapMemory(...)`, `arrayView<T>(...)` |
| Locals and parameters | `lowerCamelCase` | `bytesToRead`, `newLimit` |
| Locals holding a `Result`/`Optional` | `maybeX` | `maybeBuffer`, `maybeArray` |
| Private and protected data members | `_lowerCamelCase` | `_size`, `_dataAddress` |
| Constants (namespace scope and static class members) | `PascalCase` | `SystemCategory`, `BlockSize`, `StaticCapacity` |
| Enumerators | `PascalCase` | `SystemErrors::Overflow` |
| Macros | `SOLACE_UPPER_CASE` | `SOLACE_UNUSED`, `LIFETIME_HINT_POINTER` |
| Template parameters | `T`, `U`, `N`, or a descriptive name | `Callable`, `Args...`, `PodType` |

Members that make up the standard container or iterator interface keep their **STL snake_case
names**, so that range-`for`, `std::swap` and generic code still work: `value_type`, `size_type`,
`const_iterator`, `reference`, `begin()`, `end()`, `push_back()`, `emplace_back()` and `pop_back()`.
Don't invent new snake_case names outside that interface.

Namespace-scope constants and static class constants are the same kind of thing, so both use
`PascalCase`. Older code still uses a `k` prefix (`kProtocolTCP`, `kPadIndex`, `kMaxNbBytes`). Drop the
prefix when you change that code anyway.

## Const, `auto` and qualifiers

- Use **east const** everywhere: `T const&`, `StringView const`, `byte const*`, `auto const`.
- Use `auto` for initialised locals and pick the qualifier deliberately:

  | Intent | Example |
  | --- | --- |
  | Read-only value (the default) | `auto const bytesToRead = dest.size();` |
  | Borrow without copying | `for (auto const& item : list)` |
  | Modify an existing object | `auto& writer = encoder.writer();` |
  | Mutable or consumed local, e.g. a `Result` | `auto maybeBuffer = memManager.allocate(n);` |
  | A specific type is required | `auto const count = narrow_cast<size_type>(list.size());` |

  Write the type explicitly when there is no initialiser, or when the width matters
  (`size_type size = 0;` rather than `auto size = 0;`).
- Mark observers `const`. When a function can honour it, mark it `constexpr` and `noexcept`:
  - Default constructors are always `constexpr … noexcept`.
  - `size()`, `empty()`, `capacity()` and `equals()` are `constexpr noexcept`.
  - Moves and `swap` are `noexcept`.
  - Functions that report failure through `Result` are `noexcept`.
- Inside templates, make `noexcept` conditional on the element type rather than dropping it:
  `void clear() noexcept(std::is_nothrow_destructible<T>::value)`,
  `noexcept(std::is_nothrow_invocable_v<Callable, StringView>)`.
- Mark factories, allocators and any function whose result must not be ignored `[[nodiscard]]`, on a
  line of its own before the declaration.
- Make conversion operators `explicit`, for example `constexpr explicit operator bool() const noexcept`.
  Make single-argument constructors `explicit` unless the implicit conversion is intended, as it is for
  views.
- Use `if constexpr` and C++17 trait variables (`std::is_nothrow_copy_constructible_v<T>`) rather than
  tag dispatch. Use `std::enable_if_t<isCallable<F, …>::value, R>` to constrain callable overloads,
  following [traits/callable.hpp](../include/solace/traits/callable.hpp).
- Use if-with-initialiser for check-and-propagate: `if (auto res = sink.write(frame); !res) { return res; }`.
- Mark unused parameters with `SOLACE_UNUSED(name)`.

## Memory and ownership

- **Never allocate implicitly.** Constructors, assignment, `push_back` and similar members must not
  allocate. Capacity is fixed when an object is created. `push_back`/`emplace_back` on a full container
  return an error and never grow it.
- Create resource-owning types through **factory functions**. Each one takes a `MemoryManager&` and
  returns `Result<X, Error>`. A convenience overload without the manager forwards to
  `getSystemHeapMemoryManager()`:

  ```cpp
  template <typename T>
  [[nodiscard]]
  Result<Vector<T>, Error>
  makeVector(MemoryManager& memManager, typename Vector<T>::size_type size) noexcept {
  	auto maybeBuffer = memManager.allocate(size * sizeof(T));
  	if (!maybeBuffer) {
  		return maybeBuffer.moveError();
  	}

  	return makeVector<T>(maybeBuffer.moveResult(), 0);
  }

  template <typename T>
  [[nodiscard]]
  Result<Vector<T>, Error>
  makeVector(typename Vector<T>::size_type size) noexcept {
  	return makeVector<T>(getSystemHeapMemoryManager(), size);
  }
  ```

  The type's own constructors take already-acquired storage, such as `MemoryResource&&`, and cannot fail.
- **Owning types are move-only.** Delete the copy constructor and copy assignment. Copying is an explicit
  operation through a factory, for example `makeVector(memManager, other)`.
- **Apply the Rule of Five** to any type that manages a resource. The library's move idiom is:
  - The move constructor takes fields with `exchange(rhs._field, 0)` or `mv(rhs._field)`. Take a view field
    with `exchange(rhs._data, MutableMemoryView{})`: views are trivially copyable, so `mv` would leave the
    source still pointing at the storage.
  - Move assignment delegates to a `noexcept` `swap` member that returns `*this`.
  - The `swap` member opens with `using std::swap;`.
  - A free `inline void swap(X& a, X& b) noexcept { a.swap(b); }` sits next to the class.

  See [`Vector`](../include/solace/vector.hpp) and [`MemoryResource`](../include/solace/memoryResource.hpp).
- **Views and plain value types are trivially copyable.** `MemoryView`, `MutableMemoryView`, `StringView`,
  `ArrayView<T>`, `UUID` and `Char` follow the Rule of Zero, so they are passed and returned in registers.
  Do not declare their copy or move operations: a moved-from view is unchanged.
- Wrappers take on the properties of what they hold: `Optional<T>` is copyable when `T` is, and trivially
  copyable when `T` is.
- Check these design properties at compile time in the type's test file, with the `IsMoveOnly<T>` and
  `IsNothrowCopyable<T>` helpers from [test/typeDesign.hpp](../test/typeDesign.hpp) and
  `static_assert(std::is_trivially_copyable_v<T>)`.
- Use the library's own utilities from [utils.hpp](../include/solace/utils.hpp) instead of standard
  equivalents. This keeps `<utility>` and its transitive includes out:

  | Use | Instead of |
  | --- | --- |
  | `mv(x)` | `std::move` |
  | `fwd<T>(x)` | `std::forward` |
  | `exchange`, `narrow_cast`, `ctor`/`dtor` | their standard equivalents, `static_cast` narrowing, placement-new and manual destructor calls |

  `<type_traits>`, `<initializer_list>`, `<climits>`, `<cstring>` and `using std::swap` are fine.
- Don't use standard containers or strings (`std::vector`, `std::string`, `std::map` and so on) in the
  library. Use `Array`, `Vector`, `String`, `StringView`, `Dictionary` and `ByteBuffer<N>` instead.
  Standard types are acceptable in tests and in `test/ci`.
- No `new`/`delete` and no owning raw pointers. Raw memory addresses appear only at C and OS boundaries
  and in the memory primitives. Wrap them in a bounded view straight away (`wrapMemory(data, size)`).
  `dataAddress()` is the documented interop escape hatch.
- Annotate view types with `LIFETIME_HINT_POINTER(T)` and owning types with `LIFETIME_HINT_OWNER(T)`.
  Document which object owns the storage behind a view, and how long it must stay alive.

## Passing and returning values

- Pass by value: views (`MemoryView`, `MutableMemoryView`, `StringView`, `ArrayView<T>`), `AtomValue`,
  enums and scalars.
- Pass by `T const&`: larger read-only objects.
- Pass by `T&`: the object the operation works on, such as a `ByteReader&`, `ByteWriter&`, `Encoder&` or
  `MemoryManager&`.
- Pass by `T&&`: sinks that take ownership, such as `MemoryResource&& buffer`.
- Return results, views and small structs **by value**, never with top-level `const`. Construct them
  directly (`return {data, size};`, `return Vector<T>{…};`) or return a named local (`return frame;`).
  Don't write `return mv(local);`, which prevents named return value optimisation.
- Mark a method with `&` when it would leave the object empty, for example `Array<T> toArray() &`.
- Fluent mutators return `X&` (`return *this;`).

### Return outputs; don't write them through parameters

A function's output is its return value. Return `Result<T, Error>` when the function can fail and
`Optional<T>` when the value may be absent. Return fixed-size values whole, including `ByteBuffer<N>`
and encoder frames: copy elision builds them in the caller's storage, so this costs no allocation. For
example, `encodeBlock` in [base32.cpp](../src/base32.cpp) returns a `Base32HexEncoderFrame`, and
`decodeBlock` returns a `Result<Base32HexDecoderFrame, Error>`.

An output parameter is allowed only when the result **must** go into storage the caller already owns.
That means a buffer or container whose size is only known at run time, which the function could not
return without allocating. Reading from a stream into the caller's buffer is the typical case. In that case:

- Pass the destination as a writable view by value, such as `MutableMemoryView dest` or
  `ArrayView<T> dest`. The type shows the parameter is written to and carries its bounds.
- If the destination is an object whose own state the function updates, such as a `ByteBuffer<N>` whose
  size changes, take `T& dest`.
- Name the parameter `dest`, and make the function's name say that it writes (`read`, `write`, `copy`).
- Never use a pointer for an output. A pointer allows null, which then needs a check, and breaks the
  no-raw-pointers rule.
- Return what the caller needs to know about the write, such as the number of bytes written, rather than
  `void`.

Older APIs such as `ByteReader::readLE(uint32& value)` write a fixed-size scalar through a reference.
New APIs should return the value (`Result<uint32, Error>`).

## Errors, `Result` and `Optional`

- Return expected failures as `Result<T, Error>`. Use `Result<void, Error>` for operations with no value.
  - Succeed with `return Ok(value);` or `return Ok();`.
  - Fail with `return makeError(SystemErrors::Overflow, "ByteReader::read()");`. The tag is a string
    literal naming the function, written as `Class::method()`.
  - Use `Err(...)` when you already hold an error value.
  - Error codes belong to an `enum class` in an error domain such as
    [posixErrorDomain.hpp](../include/solace/posixErrorDomain.hpp). Each domain is identified by an
    `atom("…")` category constant and registered with `registerErrorDomain`.
- Propagate errors with an early return, then continue on the success path:

  ```cpp
  auto maybeBuffer = memManager.allocate(nbBytes);
  if (!maybeBuffer) {
  	return maybeBuffer.moveError();
  }

  auto buffer = maybeBuffer.moveResult();
  ```

  Inside a chain, `then`, `map`, `mapError`, `flatMap` and `orElse` work as well.
- Represent absent values with `Optional<T>` (including `Optional<T&>`) and return `none` for the empty
  case. Don't use sentinel values or null pointers.
- **Exceptions are for contract violations only**: an index out of range, a null passed where the
  contract forbids it, or a broken invariant. Use the helpers in
  [assert.hpp](../include/solace/assert.hpp) (`assertTrue`, `assertIndexInRange`, `assertNotNull`),
  which raise exceptions from [exception.hpp](../include/solace/exception.hpp) through `raise<…>`.
  Never use exceptions for I/O, parsing or allocation failures.
- Check bounds before subtracting sizes, narrowing counts or creating a slice.

## Documentation and comments

- Document every public type and function with a Doxygen `/** … */` block, using `@param`, `@return`,
  `@note` and `@see`. Use `///` for one-line descriptions.
- State the class invariants in the class comment (see `MemoryView` and `Vector`). Also document size
  units (bytes or elements), ownership and lifetime of borrowed data, and the conditions under which a
  function fails.
- Write `TODO(abbyssoul): …` and `FIXME(abbyssoul): …` with the owner named.
- Don't add commented-out code. If an unfinished feature still has a commented-out draft, delete the
  draft when you finish the feature.
- When removing a workaround such as `/*gcc7.2 bug: constexpr*/`, restore the qualifier it disabled.

## Tests

- Tests use GoogleTest. One file per component: `test/test_<name>.cpp`, or `test/<area>/test_<name>.cpp`.
  **Add every new test file to `TEST_SOURCE_FILES` in [test/CMakeLists.txt](../test/CMakeLists.txt).**
- File layout:

  ```cpp
  #include <solace/byteBuffer.hpp>  // Class being tested

  #include <gtest/gtest.h>


  using namespace Solace;

  TEST(TestByteBuffer, copyBytes) {
  	…
  }
  ```

- Test suites are named `TestX`. Use a `class TestX : public ::testing::Test` fixture when the tests share
  setup, such as a `MemoryManager`. Test names are `lowerCamelCase` and describe the behaviour, for example
  `testErrorByMove`.
- Put the expected value first: `EXPECT_EQ(3U, copyBytes(dest, src));`. Use unsigned literal suffixes
  (`0U`, `3U`) when comparing against `size_type`.
- Check a `Result` or `Optional` with `ASSERT_TRUE(maybeX.isOk())` or `isSome()` before unwrapping it.
  Test both the success and the error path of every fallible function.
- Use the counting types in [mockTypes.hpp](../test/mockTypes.hpp) to check that containers construct and
  destroy elements correctly, including when an exception is thrown.

## Before submitting

Run `make codecheck` (cpplint and cppcheck) and the test suite, as described in
[CONTRIBUTING.md](../CONTRIBUTING.md). Write commit messages in
[conventional-changelog](https://github.com/conventional-changelog/conventional-changelog-angular/blob/master/convention.md)
format.
