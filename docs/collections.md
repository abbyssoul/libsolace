# Containers

libsolace containers follow one rule: **memory is never allocated or grown behind the caller's back**.
Every container has a fixed upper bound chosen either at compile time (stored inline inside the object) or at
construction time (allocated once from a `MemoryManager` or adopted from a caller-owned `MemoryResource`).
When an insertion reaches capacity, it returns an `Error` inside `Result` instead of reallocating or throwing
`std::bad_alloc`.

## How libsolace differs from `std::` containers

| Property | `std::` containers (`std::vector`, `std::string`, `std::map`) | libsolace containers |
| --- | --- | --- |
| Capacity growth | Reallocate and grow silently on push/insert | Fixed at creation; never reallocate |
| Allocation site | Hidden calls to global `operator new` | Explicit `MemoryManager&` factory (`make*`) or inline storage |
| Exhaustion handling | Throws `std::bad_alloc` | Returns `Result<T, Error>` (`BasicError::Overflow` / `GenericError::NOMEM`) |
| Copying | Implicit deep copy allocates | Resource-owning containers are move-only; inline containers follow `T` |
| Borrowing | `std::span` / `std::string_view` | `ArrayView<T>`, `MemoryView`, `MutableMemoryView`, `StringView` |

Because `Array<T>::view()`, `Vector<T>::view()`, and `InplaceVector<T, N>::view()` all return `ArrayView<T>`
(or `ArrayView<T const>`), functions should accept `ArrayView<T const>` whenever they only need to read
elements — callers can then pass inline, heap-backed, or borrowed storage interchangeably.

## Container overview

| Container | Header | Capacity | Storage | Live elements | Copy / Move | Closest `std::` analogue |
| --- | --- | --- | --- | --- | --- | --- |
| `MemoryView` / `MutableMemoryView` | `<solace/memoryView.hpp>`, `<solace/mutableMemoryView.hpp>` | Runtime | Borrowed | `size()` bytes | Trivially copyable | `std::span<const std::byte>` / `std::span<std::byte>` |
| `ArrayView<T>` | `<solace/arrayView.hpp>` | Runtime | Borrowed | `size()` | Trivially copyable | `std::span<T>` |
| `StringView` | `<solace/stringView.hpp>` | Runtime (≤ 65,535 B) | Borrowed | `size()` bytes | Trivially copyable | `std::string_view` |
| `ByteBuffer<N>` | `<solace/byteBuffer.hpp>` | Compile-time (`N` B) | Inline `byte[N]` | `0..N` bytes | Copyable value | `std::array<std::byte, N>` + length |
| `InplaceVector<T, N>` | `<solace/inplaceVector.hpp>` | Compile-time (`N`) | Inline aligned storage | `0..N` | Follows `T` | C++26 `std::inplace_vector<T, N>` |
| `Array<T>` | `<solace/array.hpp>` | Runtime | `MemoryResource` | Fixed `size()` | Move-only | `std::unique_ptr<T[]>` + size |
| `Vector<T>` | `<solace/vector.hpp>` | Runtime | `MemoryResource` | `0..capacity()` | Move-only | Fixed-capacity `std::vector<T>` |
| `Dictionary<K, V>` | `<solace/dictionary.hpp>` | Runtime | Two `Vector`s | `0..capacity()` | Move-only | Flat key/value map (linear lookup) |
| `String` | `<solace/string.hpp>` | Runtime (≤ 65,535 B) | `MemoryResource` or literal | Immutable | Move-only | Immutable `std::string` |

## Choosing the right container

### Borrowed views (zero ownership, pass by value)
- **`MemoryView` / `MutableMemoryView`**: Raw bounded byte regions. Use at I/O, serialization, and C API
  boundaries, or with `ByteReader`/`ByteWriter`.
- **`ArrayView<T>`**: Typed contiguous range. Use as the default function parameter for read-only or
  in-place-mutable sequences so callers are not tied to one container type.
- **`StringView`**: Borrowed UTF-8/byte text up to 65,535 bytes. Validate untrusted external buffers with
  `makeStringView(ptr, len)` before parsing.

### Compile-time capacity, inline storage (no allocator needed)
- **`ByteBuffer<N>`**: Stack or struct-embedded byte buffer with a tracked length (`0..N`) and direct
  `ByteWriter`/`ByteReader` integration. Use for protocol frames, hash digests, and small scratch buffers.
- **`InplaceVector<T, N>`**: Variable-length collection (`0..N`) of arbitrary type `T` stored inline with
  zero heap allocation. Elements are constructed lazily in aligned storage, so `T` does not need to be
  default-constructible and may be move-only (`String`, `Array`, file handles) or non-movable.
  Use when the maximum element count is small and known at compile time (for example, endpoints or shares
  in a parsed config struct, or small fixed-bound stacks/lists). Copyability and trivial destructibility
  follow `T`, and returning it by value inside `Result<T, Error>` requires no heap allocation.

### Runtime capacity, explicit allocation (`MemoryManager` / `MemoryResource`)
- **`Array<T>`**: Use when the exact element count is known at construction time (even if only at run time).
  All `size()` elements are constructed upfront and destroyed together; there is no unused tail capacity.
  Created via `makeArray<T>(memManager, count)` or `makeArrayOf<T>(...)`.
- **`Vector<T>`**: Use when the upper bound is only known at run time and elements are appended incrementally
  via `push_back`/`emplace_back` (up to `capacity()`) and removed via `pop_back`/`clear`. Can transfer
  ownership of its live elements into an `Array<T>` via `toArray()` without reallocating.
  Created via `makeVector<T>(memManager, capacity)`.
- **`Dictionary<K, V>`**: Fixed-capacity associative container backed by parallel key and value `Vector`s.
  Best for small-to-moderate lookup tables where predictable memory use and cache-friendly linear scans
  outweigh hash-table overhead. Created via `makeDictionary<K, V>(capacity)` or caller-supplied
  `MemoryResource`s.
- **`String`**: Immutable owned string (heap-backed or referencing a static `StringLiteral` without
  allocating). For incremental text assembly into caller storage, use `StringBuilder`.

## Usage examples

### Inline storage with `InplaceVector<T, N>`

```cpp
#include <solace/inplaceVector.hpp>
#include <solace/stringView.hpp>

using namespace Solace;

Result<InplaceVector<StringView, 4>, Error>
collectTags() {
	InplaceVector<StringView, 4> tags;
	if (auto res = tags.push_back("alpha"); !res) {
		return res.moveError();
	}
	if (auto res = tags.push_back("beta"); !res) {
		return res.moveError();
	}

	return Ok(mv(tags));
}
```

### Runtime capacity with `Vector<T>` and `ArrayView<T const>`

```cpp
#include <solace/memoryManager.hpp>
#include <solace/vector.hpp>

using namespace Solace;

uint32
sumAll(ArrayView<uint32 const> values) noexcept {
	uint32 total = 0;
	for (auto const v : values) {
		total += v;
	}

	return total;
}

Result<uint32, Error>
example(MemoryManager& manager, Vector<uint32>::size_type limit) {
	auto maybeVec = makeVector<uint32>(manager, limit);
	if (!maybeVec) {
		return maybeVec.moveError();
	}

	auto& vec = maybeVec.unwrap();
	for (uint32 i = 0; i < limit; ++i) {
		if (auto res = vec.push_back(i); !res) {
			return res.moveError();
		}
	}

	// Works identically with Array<uint32>::view(), Vector<uint32>::view(),
	// and InplaceVector<uint32, N>::view().
	return Ok(sumAll(vec.view()));
}
```

## Lifetime and safety rules

- **No silent reallocation means stable pointers within a container's lifetime**, except that moving or
  swapping an `InplaceVector<T, N>` moves its elements into the destination's inline storage, invalidating
  views and iterators borrowed from it.
- **Borrowed views (`view()`, `dataView()`, `slice()`) never extend lifetime.** `Array::slice` and
  `InplaceVector::slice` delete their rvalue overloads so a slice cannot dangle from a temporary.
- **Over-aligned types** (`alignof(T) > alignof(std::max_align_t)`): `InplaceVector<T, N>` aligns its inline
  storage directly with `alignas(T)`. For `Array<T>` and `Vector<T>`, pass caller-aligned storage rather
  than relying on the heap `MemoryManager`.
