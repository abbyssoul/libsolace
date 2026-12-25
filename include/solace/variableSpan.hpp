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
 * libSolace: A OOP view for a heterogenous collection of variable sized elements
 *	@file		solace/variableSpan.hpp
 ******************************************************************************/
#pragma once
#ifndef SOLACE_VARIABLESPAN_HPP
#define SOLACE_VARIABLESPAN_HPP

#include "solace/byteReader.hpp"
#include "solace/memoryView.hpp"
#include "solace/posixErrorDomain.hpp"
#include "solace/types.hpp"


namespace Solace {

enum class EncoderType {
	Natural,
	LittleEndian,
	BigEndian
};

template <typename DatumSizeType, EncoderType E>
struct TypedChunkReader {
	static_assert(std::is_unsigned_v<DatumSizeType>, "Chunk lengths must be unsigned");

	/// Read the prefix and verify that the payload fits before returning its length.
	static Result<DatumSizeType, Error> readSize(ByteReader& reader) noexcept {
		DatumSizeType size{};
		auto		  result = [&]() {
			if constexpr (E == EncoderType::LittleEndian) {
				return reader.readLE(size);
			} else if constexpr (E == EncoderType::BigEndian) {
				return reader.readBE(size);
			} else {
				return reader.read(&size);
			}
		}();
		if (!result) {
			return result.moveError();
		}
		if (size > reader.remaining()) {
			return makeError(SystemErrors::Overflow, "VariableSpan element");
		}

		return Ok(size);
	}

	/// Return the bytes following a pre-validated prefix, including the current payload.
	static MemoryView readChunk(MemoryView src, DatumSizeType& chunkSize) {
		auto	   reader = ByteReader{src};
		auto const size	  = readSize(reader);
		assertTrue(size.isOk(), "Invalid VariableSpan data");
		chunkSize = *size;
		return reader.viewRemaining();
	}
};


template<typename T,
		 typename DatumSizeType = uint16,
		 EncoderType EncType = EncoderType::Natural>
struct VariableSpan {

	static_assert(std::is_constructible_v<T, MemoryView>, "Type must be contractable from MemoryView");

	using value_type = T;
	using size_type = uint16;
	using datum_size = DatumSizeType;

	using reference = T&;
	using const_reference = T const&;

	using pointer_type = T*;
	using const_pointer = T const*;

	struct Iterator {

		Iterator(size_type nElements, MemoryView dataView)
			: _nElements{nElements}
			, _data{dataView}
		{}

		constexpr Iterator(Iterator const& rhs) noexcept = default;
		constexpr Iterator(Iterator&& rhs) noexcept = default;

		Iterator& operator= (Iterator const& rhs) noexcept = default;
		/// Transfer the current position in the borrowed sequence.
		Iterator& operator= (Iterator&& rhs) noexcept	   = default;

		constexpr bool operator!= (Iterator const& other) const noexcept {
			return !(operator==(other));
		}

		constexpr bool operator== (Iterator const& other) const noexcept {
			return (_nElements == other._nElements);
		}

		Iterator& operator++ () {
			if (0 == _nElements) {
				return *this;  // Nowhere to go
			}

			datum_size datumSize = 0;

			auto tail = TypedChunkReader<datum_size, EncType>::readChunk(_data, datumSize);
			_data = tail.slice(datumSize, tail.size());  // skip datumSize
			_nElements -= 1;

			return *this;
		}

		value_type operator-> () const {
			assertTrue(0 < _nElements, "Index out of bounds");

			datum_size datumSize = 0;

			auto tail = TypedChunkReader<datum_size, EncType>::readChunk(_data, datumSize);
			auto data = tail.slice(0, datumSize);

			return value_type{data};
		}

		value_type operator* () const {
			return operator ->();
		}

	private:
		size_type	_nElements{};
		MemoryView	_data;
	};

	using const_iterator = Iterator;

	constexpr VariableSpan() noexcept = default;

	/// Borrow a pre-validated sequence. Use makeVariableSpan for unchecked input.
	VariableSpan(size_type nElements, MemoryView data) noexcept
		: _nElements{nElements}
		, _data{mv(data)}
	{}

	/**
	 * Check if this collection is empty.
	 * @return True is this is an empty collection.
	 */
	constexpr bool empty() const noexcept {
		return (_nElements == 0);
	}

	/**
	 * Get the number of elements in this collection.
	 * @return number of elements in this collection.
	 */
	constexpr size_type size() const noexcept {
		return _nElements;
	}

	Iterator begin() noexcept {
		return Iterator{_nElements, _data};
	}

	Iterator end() noexcept {
		return Iterator{0, _data};
	}

	const_iterator begin() const noexcept {
		return Iterator{_nElements, _data};
	}

	const_iterator end() const noexcept {
		return Iterator{0, _data};
	}


private:

	/// Number of elements in the span
	size_type _nElements{};

	/// Start of the data
	MemoryView	_data;

};


/// Validate length prefixes and payload bounds before committing any bytes to the caller's cursor.
/// The span borrows the reader's storage. Element-specific content validation belongs to the caller.
template <typename T, typename DatumSizeType = uint16, EncoderType E = EncoderType::Natural>
[[nodiscard]] Result<VariableSpan<T, DatumSizeType, E>, Error>
makeVariableSpan(ByteReader& reader, MemoryView::size_type count) noexcept {
	using Span = VariableSpan<T, DatumSizeType, E>;
	if (count > (std::numeric_limits<typename Span::size_type>::max)()) {
		return makeError(SystemErrors::Overflow, "VariableSpan count");
	}

	auto probe = ByteReader{reader.viewRemaining()};
	for (MemoryView::size_type i = 0; i < count; ++i) {
		auto size = TypedChunkReader<DatumSizeType, E>::readSize(probe);
		if (!size) {
			return size.moveError();
		}
		if constexpr (std::is_same_v<T, StringView> && sizeof(DatumSizeType) > sizeof(StringView::size_type)) {
			if (*size > StringView::MaxSize) {
				return makeError(SystemErrors::Overflow, "VariableSpan string");
			}
		}
		if (auto skipped = probe.advance(*size); !skipped) {
			return skipped.moveError();
		}
	}

	auto data = reader.readExact(probe.position());
	if (!data) {
		return data.moveError();
	}
	return {types::okTag, in_place, narrow_cast<typename Span::size_type>(count), data.unwrap().viewRemaining()};
}


}  // namespace Solace

#endif  // SOLACE_VARIABLESPAN_HPP
