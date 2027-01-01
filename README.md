# libsolace [![C++ standard][c++-standard-shield]][c++-standard-link] [![License][license-shield]][license-link]
---
[![CI][gh-action-ci-badge]][gh-action-ci-link]
[![Fuzz][gh-action-fuzz-badge]][gh-action-fuzz-link]

[![Codecov][codecov-shield]][codecov-link]
[![Coverity][coverity-shield]][coverity-link]
[![Coverage Status][coveralls-shield]][coveralls-link]
[![ConanCenter][conan-central-shield]][conan-central-latest]

[c++-standard-shield]: https://img.shields.io/badge/c%2B%2B-17/20/23-blue.svg
[c++-standard-link]: https://en.wikipedia.org/wiki/C%2B%2B#Standardization
[license-shield]: https://img.shields.io/badge/License-Apache%202.0-blue.svg
[license-link]: https://opensource.org/licenses/Apache-2.0
[codecov-shield]: https://codecov.io/gh/abbyssoul/libsolace/branch/master/graph/badge.svg
[codecov-link]: https://codecov.io/gh/abbyssoul/libsolace
[coverity-shield]: https://scan.coverity.com/projects/9728/badge.svg
[coverity-link]: https://scan.coverity.com/projects/abbyssoul-libsolace
[coveralls-shield]: https://coveralls.io/repos/github/abbyssoul/libsolace/badge.svg?branch=master
[coveralls-link]: https://coveralls.io/github/abbyssoul/libsolace?branch=master
[conan-central-shield]: https://img.shields.io/conan/v/libsolace
[conan-central-latest]: https://conan.io/center/recipes/libsolace
[gh-action-ci-badge]: https://github.com/abbyssoul/libsolace/actions/workflows/ci.yml/badge.svg
[gh-action-ci-link]: https://github.com/abbyssoul/libsolace/actions/workflows/ci.yml
[gh-action-fuzz-badge]: https://github.com/abbyssoul/libsolace/actions/workflows/fuzz.yml/badge.svg
[gh-action-fuzz-link]: https://github.com/abbyssoul/libsolace/actions/workflows/fuzz.yml


**libsolace** provides C++17 building blocks for programs that need explicit control over memory.
Use a byte cursor to encode a message into caller-owned storage, a borrowed view to parse it in place,
or a fixed-capacity collection to put a limit on how much memory a component may use.
Expected failures are returned as `Result<T, Error>`. Missing values use `Optional<T>`.

## Write and read a message

This complete example uses two bytes on the stack. It also checks that a request exceeding a
manager's budget fails. Save it as `example.cpp` and use either build method below.

```cpp
#include <solace/byteReader.hpp>
#include <solace/byteWriter.hpp>
#include <solace/memoryManager.hpp>

int
main() {
	using namespace Solace;
	byte storage[2]{};
	auto writer = ByteWriter{wrapMemory(storage)};
	if (!writer.writeLE(uint16{42})) {
		return 1;
	}

	auto reader = ByteReader{writer.viewWritten()};
	uint16 value{};
	if (!reader.readLE(value) || value != 42 || reader.remaining() != 0) {
		return 2;
	}

	auto manager = MemoryManager{8};
	auto tooLarge = manager.allocate(9);
	return tooLarge.isError() && manager.empty() ? 0 : 3;
}
```

## Containers

Unlike `std::` containers (`std::vector`, `std::string`, `std::map`), libsolace containers never
allocate implicitly and never grow past their initial capacity. Storage is either inline inside the
object (compile-time capacity) or allocated once upfront through a `MemoryManager` (runtime capacity),
and overflow is reported through `Result<T, Error>` instead of throwing `std::bad_alloc`.

| Container | Capacity | Storage | Live elements | Copy / Move |
| --- | --- | --- | --- | --- |
| `MemoryView`, `ArrayView<T>`, `StringView` | Runtime | Borrowed | `size()` | Trivially copyable |
| `ByteBuffer<N>` | Compile-time (`N` B) | Inline `byte[N]` | `0..N` bytes | Copyable value |
| `InplaceVector<T, N>` | Compile-time (`N`) | Inline aligned `T` | `0..N` | Follows `T` |
| `Array<T>` | Runtime | `MemoryResource` | Fixed `size()` | Move-only |
| `Vector<T>` | Runtime | `MemoryResource` | `0..capacity()` | Move-only |
| `Dictionary<K, V>` | Runtime | Two `Vector`s | `0..capacity()` | Move-only |
| `String` | Runtime (≤ 65,535 B) | `MemoryResource` or literal | Immutable | Move-only |

`Array<T>`, `Vector<T>`, and `InplaceVector<T, N>` all expose `view()` returning `ArrayView<T>`, so
algorithms can take `ArrayView<T const>` without depending on how the caller stores elements.
See [the containers guide](docs/collections.md) for when to use each type and examples.

## Ownership and limits

- `MemoryResource` can own storage through a disposer. `MemoryView`, `StringView` and `ArrayView`
  borrow it. Keep the storage alive for every view, including slices, subreaders and spans.
- `MemoryManager` has a stable address. It cannot be moved or swapped and must outlive all its
  allocations. Serialize access to a shared manager, including releases. Locking a manager rejects
  new allocations through that manager. Some convenience factories use the system heap manager.
- `Array<T>` constructs a fixed number of elements. `Vector<T>` and `InplaceVector<T, N>` start empty
  and grow only to their capacity. `slice(from, to)` borrows a half-open range from an lvalue.
  Use `makeArray(manager, slice)` for an independent copy. The resource overloads that accept a size
  adopt already constructed elements. Supply aligned storage yourself for over-aligned `Array`/`Vector` types.
- `StringView` stores at most 65,535 bytes. Include `<solace/error.hpp>` and use
  `makeStringView(pointer, byteCount)` for external text. Check the result before parsing.
  Direct construction with an invalid range is a contract violation and can throw.
- Byte cursors enforce `position() <= limit() <= capacity()`. A failed limit change or exact read
  leaves the cursor unchanged. `reader.readExact(n)` returns a bounded reader.
  `makeVariableSpan<StringView>(reader, count)` checks all length-prefixed fields before consuming
  any bytes. Use the raw span constructor only with prevalidated storage.
- Register error domains at startup before concurrent lookups. A conflicting registration or
  a full registry returns zero. A repeat registration of the same object returns its existing ID.

## Build this checkout

Use a C++17, C++20 or C++23 compiler, CMake 3.15 or later, Conan 2, Python, GNU Make, Bash and Ninja.
CI covers Linux and macOS. Windows jobs are experimental. The library itself has no third-party
runtime dependency. Conan supplies GoogleTest for the tests.

```sh
python3 -m pip install conan==2.34.0 cpplint==1.6.1
conan profile detect  # once, if you have no default profile
./configure --enable-debug --enable-pkgconfig --prefix="$PWD/stage"
make test examples install
make CPPSTD=20 test
```

The wrapper keeps separate trees for each build type and standard under `build/`. Re-run
`./configure` to change options. For sanitizer testing on Linux use
`./configure --enable-debug --enable-sanitizer` followed by `make test`. For Valgrind use
`./configure --enable-debug --disable-sanitizer` followed by `make verify`.

To build the example on Linux using the installed pkg-config metadata, run the following
from the checkout with `example.cpp` in the current directory.

```sh
export PKG_CONFIG_PATH="$PWD/stage/lib/pkgconfig"
c++ -std=c++17 example.cpp $(pkg-config --cflags --libs --static libsolace) -o example
./example
```

For a standalone CMake install without Conan or tests, configure with
`-DSOLACE_BUILD_TESTS=OFF -DSOLACE_BUILD_EXAMPLES=OFF` and use `cmake --build` and
`cmake --install`. Set `-DSOLACE_VERSION=x.y.z` for a source archive without Git metadata.
The installed CMake target advertises C++17. Pass your install prefix in `CMAKE_PREFIX_PATH`.

## Consume with Conan or CMake

For the development revision, run `conan create . --build=missing -s compiler.cppstd=17` and
use the reference printed by Conan. This runs unit tests and the separate package consumer.
The following `conanfile.txt` example selects the [published 0.4.1 package][conan-central-latest].
The development APIs described above may be newer.

```ini
[requires]
libsolace/0.4.1

[generators]
CMakeDeps
CMakeToolchain
```

With either the installed CMake config or Conan's generated toolchain, link your application as follows.

```cmake
find_package(libsolace REQUIRED CONFIG)
add_executable(my_app example.cpp)
target_link_libraries(my_app PRIVATE libsolace::libsolace)
```

## Contributing

For servers built with it, see [what it takes to serve a million clients](docs/million-clients.md) and how to test that.

See [the contribution guide](CONTRIBUTING.md), [coding conventions](docs/coding_convention.md)
and [release instructions](packaging/conan-center/README.md). After configuring, run
`make codecheck` for cpplint and Cppcheck and `make doc` for Doxygen HTML under `docs/html/`.
The first code check builds the pinned Cppcheck version unless `CPPCHECK_DIR` points to an existing build.

## Licensing
The library available under Apache License 2.0
Please see [`LICENSE`](LICENSE) for details.

## Authors
Please see [`AUTHORS`](AUTHORS) file for the list of contributors.
