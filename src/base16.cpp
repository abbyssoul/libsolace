/*
*  Copyright 2017 Ivan Ryabov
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
 *	@file		base16.cpp
 *	@brief		Implementation of Base16 encoder and decoder.
 ******************************************************************************/
#include "solace/base16.hpp"
#include "solace/posixErrorDomain.hpp"

#include <algorithm>  // std::min


using namespace Solace;


namespace /* anonymous */ {

constexpr byte Base16Alphabet[] = "0123456789abcdef";


/// @return Value of a hex digit, or none if the character is not a hex digit.
Optional<byte>
hexDigitValue(byte c) noexcept {
	if (c >= '0' && c <= '9') {
		return static_cast<byte>(c - '0');
	}
	if (c >= 'a' && c <= 'f') {
		return static_cast<byte>(c - 'a' + 10);
	}
	if (c >= 'A' && c <= 'F') {
		return static_cast<byte>(c - 'A' + 10);
	}

	return none;
}


Base16EncoderFrame
encode16(byte value) noexcept {
	auto frame = Base16EncoderFrame{};
	frame = {Base16Alphabet[value >> 4], Base16Alphabet[value & 0x0F]};

	return frame;
}


}  // anonymous namespace


Result<byte, Error>
Solace::base16DecodeByte(byte high, byte low) noexcept {
	auto const highValue = hexDigitValue(high);
	auto const lowValue = hexDigitValue(low);
	if (!highValue || !lowValue) {
		return makeError(BasicError::InvalidInput, "base16DecodeByte(): not a hex digit");
	}

	return Ok(static_cast<byte>((*highValue << 4) | *lowValue));
}



Base16Encoder::size_type
Base16Encoder::encodedSize(size_type len) noexcept {
	return 2 * len;
}


Result<void, Error>
Base16Encoder::write(MemoryView src) {
	auto& dest = writer();
	for (auto const value : src) {
		if (auto res = dest.write(encode16(value)); !res) {
			return res;
		}
	}

	return Ok();
}


Base16Decoder::size_type
Base16Decoder::decodedSize(size_type len) noexcept {
	return len / 2;
}


Result<void, Error>
Base16Decoder::write(MemoryView src) {
	auto const srcSize = src.size();
	if (srcSize % BlockSize != 0) {
		return makeError(BasicError::InvalidInput, "Base16Decoder::write(): input size must be even");
	}

	auto& dest = writer();
	for (size_type i = 0; i < srcSize; i += BlockSize) {
		auto maybeValue = base16DecodeByte(src[i], src[i + 1]);
		if (!maybeValue) {
			return maybeValue.moveError();
		}

		if (auto res = dest.write(*maybeValue); !res) {
			return res;
		}
	}

	return Ok();
}


Base16EncoderFrame
Base16EncodingIterator::operator* () const {
	return encode16(_range[_index]);
}


Base16EncodingIterator&
Base16EncodingIterator::operator++ () noexcept {
	_index = std::min(_index + Base16Encoder::BlockSize, _range.size());

	return *this;
}


Base16DecoderFrame
Base16DecodingIterator::operator* () const {
	auto frame = Base16DecoderFrame{};
	if (_index + 1 >= _range.size()) {  // Incomplete pair: nothing to decode
		return frame;
	}

	auto maybeValue = base16DecodeByte(_range[_index], _range[_index + 1]);
	if (maybeValue) {
		frame = {*maybeValue};
	}

	return frame;
}


Base16DecodingIterator&
Base16DecodingIterator::operator++ () noexcept {
	_index = std::min(_index + Base16Decoder::BlockSize, _range.size());

	return *this;
}
