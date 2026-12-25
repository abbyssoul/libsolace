/*
 *  Copyright 2026 Ivan Ryabov
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 */
/*******************************************************************************
 * libSolace: InplaceVector
 *	@file		solace/inplaceVector.hpp
 *	@brief		Fixed-capacity vector with inline storage
 ******************************************************************************/
#pragma once
#ifndef SOLACE_INPLACEVECTOR_HPP
#define SOLACE_INPLACEVECTOR_HPP

#include "solace/arrayView.hpp"
#include "solace/details/array_utils.hpp"
#include "solace/optional.hpp"
#include "solace/posixErrorDomain.hpp"
#include "solace/result.hpp"
#include "solace/types.hpp"
#include "solace/utils.hpp"

#include <new>  // std::launder
#include <type_traits>


namespace Solace {

namespace detail {

struct Empty {};


/// Inline storage for up to N elements of T, trivially destructible when T is.
template <typename T, size_t N, bool = std::is_trivially_destructible_v<T>>
struct InplaceVectorStorage {
	using size_type = typename ArrayView<T>::size_type;

	constexpr InplaceVectorStorage() noexcept
		: _empty{}
	{}
	~InplaceVectorStorage() noexcept = default;

	InplaceVectorStorage(InplaceVectorStorage const&) = delete;
	InplaceVectorStorage& operator= (InplaceVectorStorage const&) = delete;

	T* rawSlot(size_type index) noexcept {
		return reinterpret_cast<T*>(_storage) + index;
	}

	T* elem(size_type index) noexcept {
		return std::launder(reinterpret_cast<T*>(_storage) + index);
	}

	T const* elem(size_type index) const noexcept {
		return std::launder(reinterpret_cast<T const*>(_storage) + index);
	}

	T* dataPtr() noexcept {
		return elem(0);
	}

	T const* dataPtr() const noexcept {
		return elem(0);
	}

	T* endPtr() noexcept {
		return dataPtr() + _size;
	}

	T const* endPtr() const noexcept {
		return dataPtr() + _size;
	}

	void popLast() noexcept {
		if (_size > 0) {
			--_size;
		}
	}

	void destroyAll() noexcept {
		_size = 0;
	}

	size_type			_size{0};
	union {
		Empty			_empty;
		alignas(T) byte	_storage[N * sizeof(T)];
	};
};


template <typename T, size_t N>
struct InplaceVectorStorage<T, N, false> {
	using size_type = typename ArrayView<T>::size_type;

	constexpr InplaceVectorStorage() noexcept
		: _empty{}
	{}

	~InplaceVectorStorage() noexcept(std::is_nothrow_destructible_v<T>) {
		destroyAll();
	}

	InplaceVectorStorage(InplaceVectorStorage const&) = delete;
	InplaceVectorStorage& operator= (InplaceVectorStorage const&) = delete;

	T* rawSlot(size_type index) noexcept {
		return reinterpret_cast<T*>(_storage) + index;
	}

	T* elem(size_type index) noexcept {
		return std::launder(reinterpret_cast<T*>(_storage) + index);
	}

	T const* elem(size_type index) const noexcept {
		return std::launder(reinterpret_cast<T const*>(_storage) + index);
	}

	T* dataPtr() noexcept {
		return elem(0);
	}

	T const* dataPtr() const noexcept {
		return elem(0);
	}

	T* endPtr() noexcept {
		return dataPtr() + _size;
	}

	T const* endPtr() const noexcept {
		return dataPtr() + _size;
	}

	void popLast() noexcept(std::is_nothrow_destructible_v<T>) {
		if (_size > 0) {
			--_size;
			dtor(*elem(_size));
		}
	}

	void destroyAll() noexcept(std::is_nothrow_destructible_v<T>) {
		while (_size > 0) {
			popLast();
		}
	}

	size_type			_size{0};
	union {
		Empty			_empty;
		alignas(T) byte	_storage[N * sizeof(T)];
	};
};


/// Zero-capacity specialization: avoids zero-length array under -pedantic.
template <typename T, bool TriviallyDestructible>
struct InplaceVectorStorage<T, 0, TriviallyDestructible> {
	using size_type = typename ArrayView<T>::size_type;

	constexpr InplaceVectorStorage() noexcept = default;
	~InplaceVectorStorage() noexcept = default;

	InplaceVectorStorage(InplaceVectorStorage const&) = delete;
	InplaceVectorStorage& operator= (InplaceVectorStorage const&) = delete;

	constexpr T* dataPtr() noexcept { return nullptr; }
	constexpr T const* dataPtr() const noexcept { return nullptr; }
	constexpr T* endPtr() noexcept { return nullptr; }
	constexpr T const* endPtr() const noexcept { return nullptr; }
	constexpr void popLast() noexcept {}
	constexpr void destroyAll() noexcept {}

	size_type _size{0};
};


/// Copy, move, and swap implementation for InplaceVector; operates only on live elements [0, _size).
template <typename T, size_t N>
struct InplaceVectorBase : InplaceVectorStorage<T, N> {
	using Base = InplaceVectorStorage<T, N>;
	using typename Base::size_type;

	constexpr InplaceVectorBase() noexcept = default;

	InplaceVectorBase(InplaceVectorBase const& rhs) noexcept(std::is_nothrow_copy_constructible_v<T>)
		: Base{}
	{
		if constexpr (std::is_copy_constructible_v<T>) {
			copyElementsFrom(rhs);
		}
	}

	InplaceVectorBase(InplaceVectorBase&& rhs)
		noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_destructible_v<T>)
		: Base{}
	{
		if constexpr (std::is_move_constructible_v<T>) {
			moveElementsFrom(rhs);
		}
	}

	InplaceVectorBase& operator= (InplaceVectorBase const& rhs)
		noexcept(std::is_nothrow_copy_constructible_v<T> && std::is_nothrow_destructible_v<T>)
	{
		if (this != &rhs) {
			if constexpr (std::is_nothrow_copy_constructible_v<T> && std::is_nothrow_destructible_v<T>) {
				this->destroyAll();
				copyElementsFrom(rhs);
			} else if constexpr (std::is_copy_constructible_v<T> && std::is_move_constructible_v<T>) {
				InplaceVectorBase tmp{rhs};
				this->destroyAll();
				moveElementsFrom(tmp);
			} else if constexpr (std::is_copy_constructible_v<T>) {
				this->destroyAll();
				copyElementsFrom(rhs);
			}
		}

		return *this;
	}

	InplaceVectorBase& operator= (InplaceVectorBase&& rhs)
		noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_destructible_v<T>)
	{
		if (this != &rhs) {
			if constexpr (std::is_move_constructible_v<T>) {
				this->destroyAll();
				moveElementsFrom(rhs);
			}
		}

		return *this;
	}

protected:
	void copyElementsFrom(InplaceVectorBase const& rhs) noexcept(std::is_nothrow_copy_constructible_v<T>) {
		if constexpr (N > 0) {
			if constexpr (std::is_nothrow_copy_constructible_v<T>) {
				for (size_type i = 0; i < rhs._size; ++i) {
					ctor(*this->rawSlot(i), *rhs.elem(i));
				}
				this->_size = rhs._size;
			} else {
				ExceptionGuard<T> guard{this->rawSlot(0)};
				for (size_type i = 0; i < rhs._size; ++i) {
					ctor(*guard.pos, *rhs.elem(i));
					++guard.pos;
				}
				guard.release();
				this->_size = rhs._size;
			}
		} else {
			SOLACE_UNUSED(rhs);
		}
	}

	void moveElementsFrom(InplaceVectorBase& rhs)
		noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_destructible_v<T>)
	{
		if constexpr (N > 0) {
			if constexpr (std::is_nothrow_move_constructible_v<T>) {
				for (size_type i = 0; i < rhs._size; ++i) {
					ctor(*this->rawSlot(i), mv(*rhs.elem(i)));
				}
				this->_size = rhs._size;
				rhs.destroyAll();
			} else {
				ExceptionGuard<T> guard{this->rawSlot(0)};
				for (size_type i = 0; i < rhs._size; ++i) {
					ctor(*guard.pos, mv(*rhs.elem(i)));
					++guard.pos;
				}
				guard.release();
				this->_size = rhs._size;
				rhs.destroyAll();
			}
		} else {
			SOLACE_UNUSED(rhs);
		}
	}
};

}  // namespace detail


/**
 * Fixed-capacity vector storing up to N elements inline inside the object itself.
 *
 * InplaceVector never allocates memory. Elements are constructed lazily in aligned
 * inline storage and destroyed in reverse order when popped, cleared, or destroyed.
 * Copyability and movability follow the element type T: copyable when T is copyable,
 * move-only when T is move-only, and trivially destructible when T is trivially destructible.
 *
 * Invariants:
 *  - size() <= capacity() == N
 *  - Only slots [0, size()) hold live T objects.
 *  - Views and slices returned by view(), dataView(), and slice() borrow this object's
 *    inline storage and must not outlive or be used across moves/swaps of this vector.
 */
template <typename T, size_t N>
class LIFETIME_HINT_OWNER(T) InplaceVector
	: private detail::InplaceVectorBase<T, N>
	, private detail::EnableCopyMove<std::is_copy_constructible_v<T>, std::is_move_constructible_v<T>> {
	using Base = detail::InplaceVectorBase<T, N>;

public:
	using ViewType = ArrayView<T>;

	using value_type = T;
	using size_type  = typename ViewType::size_type;

	using Iterator       = typename ViewType::Iterator;
	using iterator       = Iterator;
	using const_iterator = typename ViewType::const_iterator;

	using reference       = typename ViewType::reference;
	using const_reference = typename ViewType::const_reference;

	using pointer       = typename ViewType::pointer_type;
	using const_pointer = typename ViewType::const_pointer;

	static constexpr size_type StaticCapacity = N;

public:
	/// Construct an empty vector with no live elements.
	constexpr InplaceVector() noexcept = default;

	InplaceVector(InplaceVector const&) = default;
	InplaceVector(InplaceVector&&) = default;
	InplaceVector& operator= (InplaceVector const&) = default;
	InplaceVector& operator= (InplaceVector&&) = default;
	~InplaceVector() = default;

public:
	/// @return True if no elements are currently stored.
	constexpr bool empty() const noexcept { return this->_size == 0; }

	/// @return Number of live elements stored in the vector.
	constexpr size_type size() const noexcept { return this->_size; }

	/// @return Maximum number of elements this vector can hold.
	static constexpr size_type capacity() noexcept { return N; }

	/// @return True if size() == capacity() and no more elements can be appended.
	constexpr bool full() const noexcept { return this->_size == N; }

	/// @return Pointer to the first element, or nullptr when capacity() == 0.
	pointer data() noexcept { return this->dataPtr(); }
	const_pointer data() const noexcept { return this->dataPtr(); }

	/// @return Iterator to the first element.
	Iterator begin() noexcept { return data(); }
	const_iterator begin() const noexcept { return data(); }

	/// @return Iterator past the last live element.
	Iterator end() noexcept { return this->endPtr(); }
	const_iterator end() const noexcept { return this->endPtr(); }

	/// @return Element at index, raising IndexOutOfRangeException if index >= size().
	reference operator[] (size_type index) { return view()[index]; }
	const_reference operator[] (size_type index) const { return view()[index]; }

	/// @return Borrowed view of the live elements [0, size()).
	ArrayView<T> view() noexcept { return arrayView<T>(dataView()); }
	ArrayView<T const> view() const noexcept { return arrayView<T const>(dataView()); }

	/// @return Borrowed byte view of the live elements: size() * sizeof(T) bytes.
	MutableMemoryView dataView() noexcept {
		return (this->_size == 0)
				? MutableMemoryView{}
				: wrapMemory(data(), sizeof(value_type) * this->_size);
	}

	MemoryView dataView() const noexcept {
		return (this->_size == 0)
				? MemoryView{}
				: wrapMemory(data(), sizeof(value_type) * this->_size);
	}

	/// @return Borrowed subrange [from, to) of this vector.
	ArrayView<T> slice(size_type from, size_type to) & { return view().slice(from, to); }
	ArrayView<T const> slice(size_type from, size_type to) const& { return view().slice(from, to); }
	ArrayView<T const> slice(size_type, size_type) const&& = delete;

	bool contains(const_reference value) const noexcept { return view().contains(value); }

	Optional<size_type> indexOf(const_reference value) const noexcept { return view().indexOf(value); }

	bool equals(InplaceVector const& other) const noexcept {
		return ((&other == this) || (view() == other.view()));
	}

	bool equals(ArrayView<T const> other) const noexcept {
		return view() == other;
	}

	/**
	 * Construct a new element in place at the end of the vector.
	 * @param args Arguments forwarded to T's constructor.
	 * @return Reference to the newly constructed element, or BasicError::Overflow if full().
	 */
	template <typename... Args>
	[[nodiscard]]
	Result<T&, Error> emplace_back(Args&&... args) {
		if constexpr (N == 0) {
			return makeError(BasicError::Overflow, "InplaceVector::emplace_back");
		} else {
			if (this->_size >= N) {
				return makeError(BasicError::Overflow, "InplaceVector::emplace_back");
			}

			auto* slot = ctor(*this->rawSlot(this->_size), fwd<Args>(args)...);
			this->_size += 1;

			return Result<T&, Error>{types::okTag, in_place, *slot};
		}
	}

	/// Append a copy of value to the end of the vector, or return BasicError::Overflow if full().
	[[nodiscard]]
	Result<T&, Error> push_back(T const& value) {
		return emplace_back(value);
	}

	/// Move-append value to the end of the vector, or return BasicError::Overflow if full().
	[[nodiscard]]
	Result<T&, Error> push_back(T&& value) {
		return emplace_back(mv(value));
	}

	/// Destroy the last element if non-empty; no-op when empty().
	void pop_back() noexcept(std::is_nothrow_destructible_v<T>) {
		this->popLast();
	}

	/// Destroy all live elements in reverse order.
	void clear() noexcept(std::is_nothrow_destructible_v<T>) {
		this->destroyAll();
	}

	/// Exchange contents with another InplaceVector of the same capacity.
	InplaceVector& swap(InplaceVector& rhs)
		noexcept(std::is_nothrow_move_constructible_v<T>
				 && std::is_nothrow_swappable_v<T>
				 && std::is_nothrow_destructible_v<T>)
	{
		if (this == &rhs) {
			return *this;
		}

		if constexpr (N > 0) {
			using std::swap;

			auto const common = (this->_size < rhs._size) ? this->_size : rhs._size;
			for (size_type i = 0; i < common; ++i) {
				swap(*this->elem(i), *rhs.elem(i));
			}

			if (this->_size > rhs._size) {
				moveTail(rhs, *this, common);
			} else if (rhs._size > this->_size) {
				moveTail(*this, rhs, common);
			}
		}

		return *this;
	}

private:
	static void moveTail(InplaceVector& dest, InplaceVector& src, size_type start)
		noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_destructible_v<T>)
	{
		if constexpr (N > 0) {
			auto const srcSize = src._size;
			if constexpr (std::is_nothrow_move_constructible_v<T>) {
				for (size_type i = start; i < srcSize; ++i) {
					ctor(*dest.rawSlot(i), mv(*src.elem(i)));
				}
			} else {
				ExceptionGuard<T> guard{dest.rawSlot(start)};
				for (size_type i = start; i < srcSize; ++i) {
					ctor(*guard.pos, mv(*src.elem(i)));
					++guard.pos;
				}
				guard.release();
			}

			dest._size = srcSize;
			while (src._size > start) {
				src.popLast();
			}
		} else {
			SOLACE_UNUSED(dest);
			SOLACE_UNUSED(src);
			SOLACE_UNUSED(start);
		}
	}
};


template <typename T, size_t N>
inline void
swap(InplaceVector<T, N>& lhs, InplaceVector<T, N>& rhs) noexcept(noexcept(lhs.swap(rhs))) {
	lhs.swap(rhs);
}


template <typename T, size_t N>
inline bool
operator== (InplaceVector<T, N> const& lhs, InplaceVector<T, N> const& rhs) noexcept {
	return lhs.equals(rhs);
}


template <typename T, size_t N>
inline bool
operator!= (InplaceVector<T, N> const& lhs, InplaceVector<T, N> const& rhs) noexcept {
	return !lhs.equals(rhs);
}


template <typename T, size_t N>
inline bool
operator== (InplaceVector<T, N> const& lhs, ArrayView<T const> rhs) noexcept {
	return lhs.equals(rhs);
}


template <typename T, size_t N>
inline bool
operator!= (InplaceVector<T, N> const& lhs, ArrayView<T const> rhs) noexcept {
	return !lhs.equals(rhs);
}


template <typename T, size_t N>
inline bool
operator== (ArrayView<T const> lhs, InplaceVector<T, N> const& rhs) noexcept {
	return rhs.equals(lhs);
}


template <typename T, size_t N>
inline bool
operator!= (ArrayView<T const> lhs, InplaceVector<T, N> const& rhs) noexcept {
	return !rhs.equals(lhs);
}

}  // End of namespace Solace
#endif  // SOLACE_INPLACEVECTOR_HPP
