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
 *	@file		byteWriter.cpp
 *	@brief		Implementation of ByteWriter
 ******************************************************************************/
#include "solace/byteWriter.hpp"
#include "solace/posixErrorDomain.hpp"
#include "solace/details/byteOrder.hpp"

#include <cstring>  // memmove

using namespace Solace;


Result<void, Error>
ByteWriter::limit(size_type newLimit) noexcept {
	if (newLimit < position() || capacity() < newLimit) {
		return makeError(SystemErrors::Overflow, "ByteWriter::limit()");
	}

	_limit = newLimit;

    return Ok();
}


Result<void, Error>
ByteWriter::position(size_type newPosition) noexcept {
    if (limit() < newPosition) {
		return makeError(SystemErrors::Overflow, "ByteWriter::position()");
    }

    _position = newPosition;
    extendTargetSize();

    return Ok();
}


Result<void, Error>
ByteWriter::advance(size_type increment) noexcept {
    if (remaining() < increment) {
		return makeError(SystemErrors::Overflow, "ByteWriter::advance()");
    }

    _position += increment;
    extendTargetSize();

    return Ok();
}


Result<void, Error>
ByteWriter::write(MemoryView::MemoryAddress srcAddr, size_type count) noexcept {
    if (count == 0) {  // It's always ok to write 0 bytes :)
        return Ok();
    }

	// position() <= limit() <= capacity(), so this one check keeps the copy inside the storage.
	if (remaining() < count) {
		return makeError(SystemErrors::Overflow, "ByteWriter::write()");
	}

	std::memmove(_storage.view().begin() + _position, srcAddr, count);
	_position += count;
	extendTargetSize();

	return Ok();
}


template <bool BigEndian, typename T>
Result<void, Error>
ByteWriter::writeWord(T value) noexcept {
	if (remaining() < sizeof(T)) {
		return makeError(SystemErrors::Overflow, "ByteWriter::write()");
	}

	auto* const dest = _storage.view().begin() + _position;
	if constexpr (BigEndian) {
		details::storeBE(dest, value);
	} else {
		details::storeLE(dest, value);
	}
	_position += sizeof(T);
	extendTargetSize();

	return Ok();
}


Result<void, Error> ByteWriter::writeLE(uint16 value) noexcept { return writeWord<false>(value); }
Result<void, Error> ByteWriter::writeLE(uint32 value) noexcept { return writeWord<false>(value); }
Result<void, Error> ByteWriter::writeLE(uint64 value) noexcept { return writeWord<false>(value); }

Result<void, Error> ByteWriter::writeBE(uint16 value) noexcept { return writeWord<true>(value); }
Result<void, Error> ByteWriter::writeBE(uint32 value) noexcept { return writeWord<true>(value); }
Result<void, Error> ByteWriter::writeBE(uint64 value) noexcept { return writeWord<true>(value); }
