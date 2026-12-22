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
 *	@file		byteReader.cpp
 *	@brief		Implementation of Byte Reader
 ******************************************************************************/
#include "solace/byteReader.hpp"
#include "solace/posixErrorDomain.hpp"
#include "solace/details/byteOrder.hpp"

#include <cstring>  // memmove

using namespace Solace;


Result<void, Error>
ByteReader::limit(size_type newLimit) noexcept {
	if (newLimit < position() || capacity() < newLimit) {
		return makeError(SystemErrors::Overflow, "ByteReader::limit()");
	}

	_limit = newLimit;

    return Ok();
}


Result<void, Error>
ByteReader::position(size_type newPosition) noexcept {
    if (limit() < newPosition) {
		return makeError(SystemErrors::Overflow, "ByteReader::position()");
    }

    _position = newPosition;

    return Ok();
}


Result<void, Error>
ByteReader::advance(size_type increment) noexcept {
    if (remaining() < increment) {
		return makeError(SystemErrors::Overflow, "ByteReader::advance()");
    }

    _position += increment;

    return Ok();
}


Result<ByteReader, Error>
ByteReader::readExact(size_type count) & noexcept {
	if (remaining() < count) {
		return makeError(SystemErrors::Overflow, "ByteReader::readExact");
	}

	auto const start = _position;
	_position += count;
	return {types::okTag, in_place, _storage.view().slice(start, _position)};
}


Result<byte, Error>
ByteReader::get() noexcept {
    if (remaining() < 1) {
		return makeError(SystemErrors::Overflow, "ByteReader::get()");
    }

    return Ok(_storage.view()[_position++]);
}

Result<byte, Error>
ByteReader::get(size_type pos) const noexcept {
    if (limit() <= pos) {
		return makeError(SystemErrors::Overflow, "ByteReader::get(position)");
    }

    return Ok(_storage.view()[pos]);
}


Result<void, Error>
ByteReader::read(MemoryView::MutableMemoryAddress dest, size_type bytesToRead) noexcept {
	// position() <= limit() <= capacity(), so this one check keeps the copy inside the storage.
	if (remaining() < bytesToRead) {
		return makeError(SystemErrors::Overflow, "ByteReader::read()");
	}

	if (bytesToRead != 0) {
		std::memmove(dest, _storage.view().begin() + _position, bytesToRead);
		_position += bytesToRead;
	}

    return Ok();
}


Result<ByteReader::size_type, Error>
ByteReader::readUpto(MemoryView::MutableMemoryAddress dest, size_type limit) noexcept {
	auto const available = remaining();
	auto const bytesToRead = (available < limit) ? available : limit;
	auto result = read(dest, bytesToRead);
	if (!result) {
		return result.moveError();
	}

	return Ok(bytesToRead);
}


Result<void, Error>
ByteReader::read(size_type offset, MutableMemoryView dest) const noexcept {
	auto const bytesToRead = dest.size();
	// Written as a subtraction so that a large offset can not wrap around.
	if (limit() < offset || limit() - offset < bytesToRead) {
		return makeError(SystemErrors::Overflow, "ByteReader::read()");
    }

	if (bytesToRead != 0) {
		std::memmove(dest.dataAddress(), _storage.view().begin() + offset, bytesToRead);
	}

    return Ok();
}


template <bool BigEndian, typename T>
Result<void, Error>
ByteReader::readWord(T& value) noexcept {
	if (remaining() < sizeof(T)) {
		return makeError(SystemErrors::Overflow, "ByteReader::read()");
	}

	auto const* const src = _storage.view().begin() + _position;
	if constexpr (BigEndian) {
		value = details::loadBE<T>(src);
	} else {
		value = details::loadLE<T>(src);
	}
	_position += sizeof(T);

	return Ok();
}


Result<void, Error> ByteReader::readLE(uint16& value) noexcept { return readWord<false>(value); }
Result<void, Error> ByteReader::readLE(uint32& value) noexcept { return readWord<false>(value); }
Result<void, Error> ByteReader::readLE(uint64& value) noexcept { return readWord<false>(value); }

Result<void, Error> ByteReader::readBE(uint16& value) noexcept { return readWord<true>(value); }
Result<void, Error> ByteReader::readBE(uint32& value) noexcept { return readWord<true>(value); }
Result<void, Error> ByteReader::readBE(uint64& value) noexcept { return readWord<true>(value); }
