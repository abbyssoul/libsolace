/*
*  Copyright 2022 Ivan Ryabov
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
 * libSolace: ByteBuffer
 *	@file		solace/byteBuffer.hpp
 *	@brief		Fixed size byte buffer
 ******************************************************************************/
#pragma once
#ifndef SOLACE_BYTEBUFFER_HPP
#define SOLACE_BYTEBUFFER_HPP

#include "solace/memoryView.hpp"
#include "solace/mutableMemoryView.hpp"

#include <initializer_list>


namespace Solace {

class ByteWriter;


/**
 * Copy as many bytes as fit from the source into the destination.
 * Source and destination may overlap.
 *
 * @param dest Memory to copy bytes into.
 * @param src Bytes to copy.
 * @return Number of bytes copied: the smaller of dest.size() and src.size().
 */
MemoryView::size_type
copyMinBytes(MutableMemoryView dest, MemoryView src) noexcept;


/// Part of ByteBuffer that does not depend on its capacity.
struct ByteBufferBase {
	using size_type = MemoryView::size_type;

	/// @return Number of bytes of data held by the buffer.
	constexpr size_type size() const noexcept { return _size; }

	/// @return True if the buffer holds no data.
	constexpr bool empty() const noexcept { return (_size == 0); }

protected:
	/// A writer over this buffer keeps its size up to date.
	friend class ByteWriter;

	size_type	_size{0};
};


/**
 * Byte buffer with a fixed capacity of N bytes, stored inside the object itself.
 * A ByteBuffer never allocates memory. It is a value type: copying or moving a buffer copies its bytes.
 *
 * Invariant:
 *  - size() <= capacity()
 *  - data() is the first size() bytes of storage()
 */
template <size_t N>
struct ByteBuffer : public ByteBufferBase {
	using ByteBufferBase::size_type;
	using ThisBuffer = ByteBuffer<N>;

	static size_t constexpr StaticCapacity = N;

	/// Construct an empty buffer.
	constexpr ByteBuffer() noexcept = default;

	/**
	 * Construct a buffer holding a copy of the given bytes.
	 * @param view Bytes to copy. Only the first capacity() bytes are copied.
	 */
	explicit ByteBuffer(MemoryView view) noexcept {
		write(view);
	}

	/**
	 * Construct a buffer holding the given bytes, for example: ByteBuffer<4>{0xDE, 0xAD, 0xBE, 0xEF}.
	 * @param data Bytes to copy. Only the first capacity() bytes are copied.
	 */
	ByteBuffer(std::initializer_list<byte> data) noexcept {
		write(data);
	}

	ThisBuffer& swap(ThisBuffer& rhs) noexcept {
		using std::swap;

		for (size_type i = 0; i < N; ++i) {
			swap(_buffer[i], rhs._buffer[i]);
		}
		swap(_size, rhs._size);

		return *this;
	}

	/// @return Maximum number of bytes the buffer can hold.
	static constexpr size_type capacity() noexcept { return N; }

	/// @return View of the data held by the buffer: the first size() bytes.
	MemoryView data() const noexcept { return storage().slice(0, _size); }
	MutableMemoryView data() noexcept { return storage().slice(0, _size); }

	/// @return View of the whole storage of the buffer: capacity() bytes.
	MemoryView storage() const noexcept { return wrapMemory(_buffer); }
	MutableMemoryView storage() noexcept { return wrapMemory(_buffer); }

	/**
	 * Replace the content of the buffer with a copy of the given bytes.
	 * @param src Bytes to copy. Only the first capacity() bytes are copied.
	 * @return Number of bytes copied, which is the new size() of the buffer.
	 */
	size_type
	write(MemoryView src) noexcept {
		_size = copyMinBytes(storage(), src);

		return _size;
	}

	size_type
	write(std::initializer_list<byte> data) noexcept {
		return write(wrapMemory(data.begin(), data.size()));
	}

	ThisBuffer& operator= (std::initializer_list<byte> data) noexcept {
		write(data);

		return *this;
	}

	/**
	 * Set the size of the data held by the buffer, after its storage() was written to directly.
	 * @param newSize New size of the data in bytes. Values greater than capacity() are reduced to capacity().
	 * @return The new size().
	 */
	size_type resetSize(size_type newSize) noexcept {
		_size = (newSize < capacity()) ? newSize : capacity();

		return _size;
	}

	/// @note No bounds checking: index must be less than capacity().
	byte operator[] (size_type index) const noexcept {
		return _buffer[index];
	}

private:
	byte		_buffer[N]{};
};


template <size_t N>
void swap(ByteBuffer<N>& lhs, ByteBuffer<N>& rhs) noexcept {
	lhs.swap(rhs);
}

}  // End of namespace Solace
#endif  // SOLACE_BYTEBUFFER_HPP
