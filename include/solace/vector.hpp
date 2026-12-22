/*
 *  Copyright 2016 Ivan Ryabov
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
 * libSolace:
 *  @brief		Fixed size vector container
 *	@file		solace/vector.hpp
 ******************************************************************************/
#pragma once
#ifndef SOLACE_VECTOR_HPP
#define SOLACE_VECTOR_HPP

#include "solace/types.hpp"

#include "solace/array.hpp"
#include "solace/arrayView.hpp"
#include "solace/memoryManager.hpp"
#include "solace/mutableMemoryView.hpp"
#include "solace/posixErrorDomain.hpp"

#include "solace/details/array_utils.hpp"
#include "solace/traits/callable.hpp"


#include <initializer_list>

namespace Solace {

/** Fixed size vector.
 * A collection of up-to N elements. Very similar to std::vector with the
 * key difference that all the memory is allocated upfront and never re-allocated.
 *
 * Invariant:
 *  - size() := _nextInsertPosition
 *  - capacity() := _buffer.size() / sizeof(value_type)
 *  - size() <= capacity()
 */
template <typename T>
class Vector {
public:
	using ViewType = ArrayView<T>;

	using value_type = T;
	using size_type	 = typename ViewType::size_type;

	using Iterator		 = typename ViewType::Iterator;
	using const_iterator = typename ViewType::const_iterator;

	using reference		  = typename ViewType::reference;
	using const_reference = typename ViewType::const_reference;

	using pointer		= typename ViewType::pointer_type;
	using const_pointer = typename ViewType::const_pointer;

public:
	inline ~Vector() { dispose(); }

	/** Construct an empty array */
	constexpr Vector() noexcept = default;

	Vector(Vector const&)			 = delete;
	Vector& operator=(Vector const&) = delete;

	/** Construct a new array by moving content of a given array */
	constexpr Vector(Vector<T>&& rhs) noexcept
		: _buffer{mv(rhs._buffer)}
		, _nextInsertPosition{exchange(rhs._nextInsertPosition, 0)} {}

	Vector<T>& operator=(Vector<T>&& rhs) noexcept {
		swap(rhs);

		return (*this);
	}

	/**
	 * Construct empty vector with zero capacity.
	 */
	constexpr explicit Vector(decltype(nullptr)) noexcept {}

	/// Adopt aligned storage containing count live elements. Use makeVector to check external storage.
	Vector(MemoryResource&& buffer, size_type count)
		: _buffer{mv(buffer)}
		, _nextInsertPosition{count} {
		assertTrue(details::validStorage<T>(_buffer, count), "Invalid Vector storage");
	}

public:
	Vector<T>& swap(Vector<T>& rhs) noexcept {
		using std::swap;
		swap(_buffer, rhs._buffer);
		swap(_nextInsertPosition, rhs._nextInsertPosition);

		return (*this);
	}

	inline Vector& operator=(decltype(nullptr)) {
		dispose();
		return *this;
	}

	bool equals(Vector<T> const& other) const noexcept { return ((&other == this) || (view() == other.view())); }


	/**
	 * Check if this collection is empty.
	 * @return True, if this is an empty collection.
	 */
	constexpr bool empty() const noexcept { return (_nextInsertPosition == 0); }

	/**
	 * Get the number of elements in this array
	 * @return The size of this finite collection
	 */
	constexpr size_type size() const noexcept { return _nextInsertPosition; }

	/**
	 * Get capacity of the vector.
	 * Once the vector.size() == capacity() no more elements can be pushed into the vector.
	 * @return Max number of elements that can be pushed into this collection.
	 */
	constexpr size_type capacity() const noexcept { return _buffer.size() / sizeof(T); }

	/**
	 * Check if this collection is full.
	 * @return True, if this there is no more room to add elements into this collection.
	 */
	constexpr bool full() const noexcept { return (capacity() == size()); }

	/**
	 * Return iterator to beginning of the collection
	 * @return iterator to beginning of the collection
	 */
	const_iterator begin() const noexcept { return view().begin(); }

	Iterator begin() noexcept { return view().begin(); }

	/**
	 * Return iterator to end of the collection
	 * @return iterator to end of the collection
	 */
	const_iterator end() const noexcept { return view().end(); }

	Iterator end() noexcept { return view().end(); }

	ArrayView<const T> slice(size_type from, size_type to) const { return view().slice(from, to); }

	ArrayView<T> slice(size_type from, size_type to) { return view().slice(from, to); }

	/// @return View of the bytes of the elements held by the vector: the first size() * sizeof(T) bytes of its storage.
	MemoryView dataView() const noexcept { return _buffer.view().slice(0, sizeof(value_type) * size()); }

	/// @return Writable view of the bytes of the elements held by the vector.
	MutableMemoryView dataView() noexcept { return _buffer.view().slice(0, sizeof(value_type) * size()); }

	ArrayView<T const> view() const noexcept {
		return arrayView<T const>(_buffer.view().slice(0, sizeof(value_type) * size()));
	}

	ArrayView<T> view() noexcept { return arrayView<T>(_buffer.view().slice(0, sizeof(value_type) * size())); }

	bool contains(const_reference value) const noexcept { return view().contains(value); }

	Optional<size_type> indexOf(const_reference value) const noexcept { return view().indexOf(value); }

	template <typename... Args>
	Result<T&, Error> emplace_back(Args&&... args) {
		if (capacity() <= size()) {
			return makeError(BasicError::Overflow, "Vector::emplace_back");
		}

		auto arena = _buffer.view().template sliceFor<value_type>(size());

		if (arena.empty()) {
			return makeError(BasicError::Overflow, "Vector::emplace_back");
		}


		auto value = arena.template construct<value_type>(fwd<Args>(args)...);
		_nextInsertPosition += 1;

		return Result<T&, Error>{types::okTag, in_place, *value};
	}

	auto push_back(T const& value) { return emplace_back(value); }

	const_reference operator[](size_type index) const { return view()[index]; }


	/** Removes the last element of the container.
	 * Last element is destroyed and containter size decremented by one.
	 * @note This method modifies container size thus invalidating all iterators.
	 * @note No exception is thrown if element doesn't throw on destruction.
	 */
	void pop_back() noexcept(std::is_nothrow_destructible<T>::value) {
		if (size() < 1) {
			return;
		}

		_nextInsertPosition -= 1;
		_buffer.view().template sliceFor<value_type>(_nextInsertPosition).template destruct<value_type>();
	}


	/** Remove all elements from the container.
	 * @note This method modifies container size thus invalidating all iterators.
	 * @note No exception is thrown if element doesn't throw on destruction.
	 */
	void clear() noexcept(std::is_nothrow_destructible<T>::value) {
		while (size() > 0) {
			pop_back();
		}
	}


	/**
	 * Transfer content of this vector into an array
	 * @return An array owning the content.
	 */
	Array<T> toArray() & noexcept { return {mv(_buffer), exchange(_nextInsertPosition, 0)}; }

protected:
	inline void dispose() {
		auto v = view();
		for (auto& i : v) {
			dtor(i);
		}

		_nextInsertPosition = 0;
	}

	template <typename U>
	friend class Array;

	template <typename U>
	friend class ArrayBuilder;

private:
	MemoryResource _buffer;
	size_type	   _nextInsertPosition{0};
};


template <typename T>
bool
operator==(Vector<T> const& v, decltype(nullptr)) noexcept {
	return v.empty();
}
template <typename T>
bool
operator!=(Vector<T> const& v, decltype(nullptr)) noexcept {
	return !v.empty();
}
template <typename T>
bool
operator==(decltype(nullptr), Vector<T> const& v) noexcept {
	return v.empty();
}
template <typename T>
bool
operator!=(decltype(nullptr), Vector<T> const& v) noexcept {
	return !v.empty();
}

template <typename T>
bool
operator==(Vector<T> const& v, Vector<T> const& other) noexcept {
	return v.equals(other);
}
template <typename T, typename V>
bool
operator==(Vector<T> const& v, Vector<V> const& other) noexcept {
	return v.equals(other);
}
template <typename T>
bool
operator!=(Vector<T> const& v, Vector<T> const& other) noexcept {
	return !v.equals(other);
}
template <typename T, typename V>
bool
operator!=(Vector<T> const& v, Vector<V> const& other) noexcept {
	return !v.equals(other);
}


template <typename T>
bool
operator==(Vector<T> const& v, ArrayView<T> const& other) noexcept {
	return v.view().equals(other);
}
template <typename T>
bool
operator==(ArrayView<T> const& other, Vector<T> const& v) noexcept {
	return v.view().equals(other);
}

template <typename T>
bool
operator!=(Vector<T> const& v, ArrayView<T> const& other) noexcept {
	return !v.view().equals(other);
}
template <typename T>
bool
operator!=(ArrayView<T> const& other, Vector<T> const& v) noexcept {
	return !v.view().equals(other);
}

template <typename T, typename U>
bool
operator==(Vector<T> const& v, const ArrayView<U>& other) noexcept {
	return v.view().equals(other);
}

template <typename T, typename U>
bool
operator!=(Vector<T> const& v, const ArrayView<U>& other) noexcept {
	return !v.view().equals(other);
}


/**
 * Create an empty zero-capacity vector
 * @return A newly constructed empty, zero-capacity vector.
 */
template <typename T>
[[nodiscard]]
constexpr Vector<T>
makeVector() noexcept {
	return {};
}


/**
 * Create a new vector with a given memory resource.
 * Capacity of the resulting container is determined by the size of the resource.
 * @return A newly constructed empty vector.
 */
template <typename T>
[[nodiscard]]
Vector<T>
makeVector(MemoryResource&& memory) {
	return {mv(memory), 0};
}

template <typename T>
[[nodiscard]]
Result<Vector<T>, Error>
makeVector(MemoryResource&& memory, typename Vector<T>::size_type size) noexcept {
	// The caller has already constructed the first size elements.
	if (!details::validStorage<T>(memory, size)) {
		return makeError(BasicError::InvalidInput, "makeVector storage");
	}
	return {types::okTag, in_place, mv(memory), size};
}

/**
 * Vector factory method: create a vector on the heap with a specified capacity.
 * @param memManager Memory manager to use to allocate space for the array.
 * @param size Max number of elements to be stored in a vector.
 * @return A newly constructed empty vector of the required capacity.
 */
template <typename T>
[[nodiscard]]
Result<Vector<T>, Error>
makeVector(MemoryManager& memManager, typename Vector<T>::size_type size) noexcept {
	auto maybeBuffer = details::allocateStorage<T>(memManager, size);
	if (!maybeBuffer) {
		return maybeBuffer.moveError();
	}

	return makeVector<T>(maybeBuffer.moveResult(), 0);
}


/**
 * Vector factory method: create a vector on the heap with a specified capacity.
 * @param size Max number of elements to be stored in a vector.
 * @return A newly constructed empty vector of the required capacity.
 */
template <typename T>
[[nodiscard]]
Result<Vector<T>, Error>
makeVector(typename Vector<T>::size_type size) noexcept {
	return makeVector<T>(getSystemHeapMemoryManager(), size);
}


/** Construct a new vector from an array view
 * @param memManager Memory manager to use to allocate space for the array.
 * @param array Array view to copy elements from.
 * @return A newly constructed empty vector of the required capacity.
 */
template <typename T>
[[nodiscard]]
Result<Vector<T>, Error>
makeVector(MemoryManager& memManager, ArrayView<T const> array) {
	auto maybeBuffer = details::allocateStorage<T>(memManager, array.size());
	if (!maybeBuffer) {
		return maybeBuffer.moveError();
	}

	auto dest = arrayView<T>(maybeBuffer.unwrap().view());  // No except

	CopyConstructArray_<RemoveConst<T>, Decay<T*>, false>::apply(dest, array);  // May throw if copy-ctor throws

	return makeVector<T>(maybeBuffer.moveResult(), array.size());
}


/** Construct a new vector from an array view
 * @param array Array view to copy elements from.
 * @return A newly constructed vector of the required capacity.
 */
template <typename T>
[[nodiscard]]
Result<Vector<T>, Error>
makeVector(ArrayView<T const> array) {
	return makeVector<T>(getSystemHeapMemoryManager(), array);
}


/** Create a copy of the given vector, using custom memory manager.
 * @param memManager Memory manager to use to allocate space for the array.
 * @param other Vector to copy elements from.
 * @return A newly constructed vector of the required capacity.
 */
template <typename T>
[[nodiscard]]
auto
makeVector(MemoryManager& memManager, Vector<T> const& other) {
	return makeVector(memManager, other.view());
}


/** Create an on the heap copy of the given vector
 * @param other Vector to copy elements from.
 * @return A newly constructed vector of the required capacity.
 */
template <typename T>
[[nodiscard]]
auto
makeVector(Vector<T> const& other) {
	return makeVector(other.view());
}


/** Construct a new vector from a C-style array
 * @param memManager Memory manager to use to allocate space for the array.
 * @param carry C-style arrya to copy elements from.
 * @param size Max number of elements to be stored in a vector. Should be no more then the size of the c-array.
 * @return A newly constructed vector of the required capacity.
 */
template <typename T>
[[nodiscard]]
Result<Vector<T>, Error>
makeVector(MemoryManager& memManager, T const* carray, typename Vector<T>::size_type len) {
	if (!details::fitsElementCount<T>(len)) {
		return makeError(SystemErrors::Overflow, "makeVector");
	}
	if (len && !carray) {
		return makeError(BasicError::InvalidInput, "makeVector");
	}
	return makeVector(memManager, arrayView(carray, len));
}

/** Construct a new vector from a C-style array
 * @param carry C-style arrya to copy elements from.
 * @param size Max number of elements to be stored in a vector. Should be no more then the size of the c-array.
 * @return A newly constructed vector of the required capacity.
 */
template <typename T>
[[nodiscard]]
auto
makeVector(T const* carray, typename Vector<T>::size_type len) {
	return makeVector(getSystemHeapMemoryManager(), carray, len);
}

/**
 * Vector factory function.
 * @param memManager Memory manager to use to allocate space for the array.
 * @param list A list of values to construct a vector from.
 * @return A newly constructed vector with given items.
 */
template <typename T>
[[nodiscard]]
Result<Vector<T>, Error>
makeVectorOf(MemoryManager& memManager, std::initializer_list<T> list) {
	auto const vectorSize  = narrow_cast<typename Vector<T>::size_type>(list.size());
	auto	   maybeBuffer = details::allocateStorage<T>(memManager, vectorSize);
	if (!maybeBuffer) {
		return maybeBuffer.moveError();
	}

	auto arr = arrayView<T>(maybeBuffer.unwrap().view());
	if constexpr (std::is_nothrow_copy_constructible<T>::value) {
		auto pos = arr.begin();
		for (T const& i : list) {
			ctor(*pos++, i);
		}
	} else {
		ExceptionGuard<T> guard{arr.begin()};
		for (T const& i : list) {
			ctor(*guard.pos, i);
			++guard.pos;
		}
		guard.release();
	}

	return makeVector<T>(maybeBuffer.moveResult(), vectorSize);
}

/**
 * Vector factory function.
 * @param list A list of values to construct a vector from.
 * @return A newly constructed vector with given items.
 */
template <typename T>
[[nodiscard]]
Result<Vector<T>, Error>
makeVectorOf(std::initializer_list<T> list) {
	return makeVectorOf<T>(getSystemHeapMemoryManager(), list);
}

/**
 * Vector factory function.
 * @return A newly constructed vector with given items.
 */
template <typename T, typename... Args>
[[nodiscard]]
Result<Vector<T>, Error>
makeVectorOf(Args&&... args) {
	using size_type		   = typename Vector<T>::size_type;
	auto const vectorSize  = narrow_cast<size_type>(sizeof...(args));
	auto	   maybeBuffer = details::allocateStorage<T>(getSystemHeapMemoryManager(), vectorSize);
	if (!maybeBuffer) {
		return maybeBuffer.moveError();
	}

	auto values = arrayView<T>(maybeBuffer.unwrap().view());

	values.emplaceAll(fwd<Args>(args)...);

	return makeVector<T>(maybeBuffer.moveResult(), vectorSize);
}


}  // End of namespace Solace
#endif  // SOLACE_VECTOR_HPP
