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
 * libSolace
 *	@file		solace/details/string_utils.hpp
 *  @brief		Implementation details for error string.
 * Note: Not to be included directly.
 ******************************************************************************/
#pragma once
#ifndef SOLACE_DETAILS_STRING_UTILS_HPP
#define SOLACE_DETAILS_STRING_UTILS_HPP

#include "solace/stringView.hpp"

namespace Solace {
namespace details {

/**
 * A short and limited string to be used in error handling.
 * Short string owns the memory it is given.
 */
struct ErrorString {

	using value_type = StringView::value_type;
	using size_type = StringView::size_type;

	~ErrorString() noexcept;

	/// Deep copy, needed because thrown exceptions must be copy-constructible.
	/// If the copy can not allocate, it holds an empty message.
	ErrorString(ErrorString const& rhs) noexcept
		: ErrorString{rhs.view()}
	{}

	ErrorString& operator= (ErrorString const& rhs) noexcept {
		return (*this = ErrorString{rhs});
	}

	ErrorString(ErrorString&& rhs) noexcept
		: _size{exchange(rhs._size, size_type{0})}
		, _message{exchange(rhs._message, nullptr)}
	{}

	ErrorString& operator= (ErrorString&& rhs) noexcept {
		// Swap so that rhs releases the message this one owned.
		_size = exchange(rhs._size, _size);
		_message = exchange(rhs._message, _message);

		return *this;
	}

	/// Copies the view into owned memory. If allocation fails, the message is empty.
	ErrorString(StringView view) noexcept;

	ErrorString(char* data, size_type size) noexcept
		: _size{size}
		, _message{data}
	{}

	size_type size() const noexcept { return _size; }

	value_type const* c_str() const noexcept { return _message; }
	StringView view() const noexcept { return {_message, _size}; }

private:

	size_type		_size;
	// Owned memory
	value_type*		_message;
};



struct StringWriter {
	using size_type = details::ErrorString::size_type;
	using value_type = details::ErrorString::value_type;

	static size_type measure(StringView value) noexcept { return value.size(); }

	static size_type measure(int16 value) noexcept;
	static size_type measure(int32 value) noexcept;
	static size_type measure(int64 value) noexcept;

	static size_type measure(uint16 value) noexcept;
	static size_type measure(uint32 value) noexcept;
	static size_type measure(uint64 value) noexcept;

	template<size_t N>
	static constexpr size_type measure(char const (&SOLACE_UNUSED(str))[N]) noexcept {  // NOLINT(whitespace/parens)
		return N;
	}


	StringWriter(size_type memSize) noexcept;

	StringWriter& append(StringView data) noexcept;

	StringWriter& appendFormatted(int16 value) noexcept;
	StringWriter& appendFormatted(int32 value) noexcept;
	StringWriter& appendFormatted(int64 value) noexcept;

	StringWriter& appendFormatted(uint16 value) noexcept;
	StringWriter& appendFormatted(uint32 value) noexcept;
	StringWriter& appendFormatted(uint64 value) noexcept;

	StringWriter& append(const char* value) noexcept;


	size_type remaining() const noexcept { return _size - _offset; }
	value_type* currentBuffer() const noexcept { return _buffer + _offset; }

	details::ErrorString build() noexcept {
		_size = 0;
		return {exchange(_buffer, nullptr), exchange(_offset, size_type{0})};
	}

	size_type		_size;
	size_type		_offset;
	value_type*		_buffer;
};
}  // namespace details
}  // namespace Solace
#endif  // SOLACE_DETAILS_STRING_UTILS_HPP
