/*
*  Copyright 2018 Ivan Ryabov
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
 *	@file		solace/stringView.cpp
 *	@brief		Implementation of string view class.
 ******************************************************************************/
#include "solace/stringView.hpp"
#include "solace/posixErrorDomain.hpp"

#include <cstring>      // strlen, memcmp, memchr
#include <algorithm>    // std::min


using namespace Solace;


StringView::StringView(char const* data)
	: StringView{data, data ? std::strlen(data) : 0} {}


Result<StringView, Error>
Solace::makeStringView(char const* data, MemoryView::size_type count) noexcept {
	if (count > StringView::MaxSize) {
		return makeError(SystemErrors::Overflow, "makeStringView");
	}
	if (!data && count) {
		return makeError(BasicError::InvalidInput, "makeStringView");
	}

	return Ok(StringView{data, count});
}


Result<StringView, Error>
Solace::makeStringView(MemoryView data) noexcept {
	return makeStringView(static_cast<char const*>(data.dataAddress()), data.size());
}


Result<StringView, Error>
Solace::makeStringView(char const* data) noexcept {
	return makeStringView(data, data ? std::strlen(data) : 0);
}


bool
StringView::equalsCString(char const* data) const noexcept {
	auto const view = makeStringView(data);
	return view && equals(*view);
}


bool
StringView::equals(StringView str) const noexcept {
	return (_size == str._size) &&
			((_size == 0) || (_data == str._data) || (std::memcmp(_data, str._data, _size) == 0));
}


int
StringView::compareTo(StringView x) const noexcept {
	// Lexicographic byte order: the first differing byte decides, otherwise the shorter view comes first.
	auto const common = std::min(_size, x._size);
	if (common != 0) {
		auto const diff = std::memcmp(_data, x._data, common);
		if (diff != 0) {
			return diff;
		}
	}

	return (_size < x._size) ? -1 : ((_size > x._size) ? 1 : 0);
}


StringView
StringView::substring(size_type from, size_type to) const noexcept {
    auto const thisSize = size();

    // `from` is constrained to [0, size())
    // `to` is constrained to [from, size())
    from = std::min(from, thisSize);
    to = std::min(thisSize, std::max(to, from));
    size_type const newSize = to - from;

    return {newSize, _data + from};
}


Optional<StringView::size_type>
StringView::indexOf(value_type ch, size_type fromIndex) const noexcept {
	if (_size <= fromIndex) {
		return none;
	}

	auto const* const found = static_cast<value_type const*>(std::memchr(_data + fromIndex, ch, _size - fromIndex));
	if (found == nullptr) {
		return none;
	}

	return Optional<size_type>{narrow_cast<size_type>(found - _data)};
}


Optional<StringView::size_type>
StringView::indexOf(StringView str, size_type fromIndex) const noexcept {
	auto const strSize = str.size();
	// An empty needle matches nothing.
	if (strSize == 0 || _size < strSize || _size - strSize < fromIndex) {
		return none;
	}

	// Indices are size_t: a size_type counter would wrap at the largest view size.
	size_t const lastStart = _size - strSize;
	for (size_t i = fromIndex; i <= lastStart; ++i) {
		// memchr finds the next candidate first byte, memcmp confirms the rest.
		auto const* const candidate = static_cast<value_type const*>(
					std::memchr(_data + i, str._data[0], lastStart - i + 1));
		if (candidate == nullptr) {
			break;
		}

		i = static_cast<size_t>(candidate - _data);
		if (std::memcmp(candidate + 1, str._data + 1, strSize - 1) == 0) {
			return Optional<size_type>{narrow_cast<size_type>(i)};
		}
	}

	return none;
}


Optional<StringView::size_type>
StringView::lastIndexOf(StringView str, size_type fromIndex) const noexcept {
	auto const strSize = str.size();
	// An empty needle matches nothing.
	if (strSize == 0 || _size < strSize || _size - strSize < fromIndex) {
		return none;
	}

	// Scan backwards so the first match is the last one; stop at fromIndex.
	for (size_t end = _size - strSize + 1; end > fromIndex; --end) {
		auto const i = end - 1;
		if (_data[i] == str._data[0] && std::memcmp(_data + i, str._data, strSize) == 0) {
			return Optional<size_type>{narrow_cast<size_type>(i)};
		}
	}

	return none;
}


Optional<StringView::size_type>
StringView::lastIndexOf(value_type ch, size_type fromIndex) const noexcept {
	// Scan backwards so the first match is the last one; stop at fromIndex.
	for (size_t end = _size; end > fromIndex; --end) {
		if (_data[end - 1] == ch) {
			return Optional<size_type>{narrow_cast<size_type>(end - 1)};
		}
	}

	return none;
}


bool
StringView::startsWith(StringView prefix) const noexcept {
    auto const prefixSize = prefix.size();
    if (size() < prefixSize) {
        return false;
    }

    return prefix.equals(substring(0, prefixSize));
}


bool
StringView::endsWith(StringView suffix) const noexcept {
    auto const thisSize = size();
    auto const suffixSize = suffix.size();
    if (thisSize < suffixSize) {
        return false;
    }

//    return strncmp(_data + (size() - str.size()), str._data, str.size());
    return suffix.equals(substring(thisSize - suffixSize));
}


StringView
StringView::trim() const noexcept {
    size_type fromIndex = 0;

    while (fromIndex < length() && Char::isWhitespace(_data[fromIndex])) {
        ++fromIndex;
    }

    size_type toIndex = length();
    while (fromIndex + 1 < toIndex && Char::isWhitespace(_data[toIndex - 1])) {
        --toIndex;
    }

    return substring(fromIndex, toIndex);
}

StringView
StringView::trim(value_type delim) const noexcept {
    size_type fromIndex = 0;

    while (fromIndex < length() && _data[fromIndex] == delim) {
        ++fromIndex;
    }

    size_type toIndex = length();
    while (fromIndex + 1 < toIndex && _data[toIndex - 1] == delim) {
        --toIndex;
    }

    return substring(fromIndex, toIndex);
}


SOLACE_NO_SANITIZE("unsigned-integer-overflow")
uint64
StringView::hashCode() const noexcept {
	uint64 const prime = 31;

	uint64 result = 0;
	for (size_type i = 0; i < _size; ++i) {
		result = static_cast<uint64>(_data[i]) + (result * prime);
    }

    return result;
}
