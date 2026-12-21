/*
*  Copyright 2021 Ivan Ryabov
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
 *	@file		base32.cpp
 *	@brief		Implementation of Base32 encoder and decoder.
 ******************************************************************************/
#include "solace/base32.hpp"

#include "solace/posixErrorDomain.hpp"

#include <algorithm>  // std::min


using namespace Solace;


namespace /* anonymous */ {

using size_type = Encoder::size_type;

constexpr byte PadCharacter = '=';
constexpr byte Base32hexAlphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";

/// Number of significant characters in an encoded block, indexed by the number of source bytes [0, 5].
constexpr size_type EncodedChars[] = {0, 2, 4, 5, 7, 8};


/// @return Number of bytes encoded by the given number of significant characters, or 0 if the count is invalid.
constexpr size_type
decodedBytes(size_type nbChars) noexcept {
	switch (nbChars) {
	case 2: return 1;
	case 4: return 2;
	case 5: return 3;
	case 7: return 4;
	case 8: return 5;
	default: return 0;
	}
}


/// @return Value of a Base32hex digit, or none if the character is not in the alphabet. Accepts lower case.
Optional<byte>
base32hexDigitValue(byte c) noexcept {
	if (c >= '0' && c <= '9') {
		return static_cast<byte>(c - '0');
	}
	if (c >= 'A' && c <= 'V') {
		return static_cast<byte>(c - 'A' + 10);
	}
	if (c >= 'a' && c <= 'v') {
		return static_cast<byte>(c - 'a' + 10);
	}

	return none;
}


/// Encode up to 5 bytes into one 8-character block, padded with '='.
Base32HexEncoderFrame
encodeBlock(MemoryView block) noexcept {
	auto frame = Base32HexEncoderFrame{};
	auto const blockSize = block.size();
	if (blockSize == 0) {
		return frame;
	}

	// Pack the block into the top 40 bits.
	uint64 bits = 0;
	for (auto const value : block) {
		bits = (bits << 8) | value;
	}
	bits <<= 8 * (Base32hexEncoder::BlockSize - blockSize);

	byte encoded[Base32hexDecoder::BlockSize];
	auto const nbChars = EncodedChars[blockSize];
	for (size_type i = 0; i < Base32hexDecoder::BlockSize; ++i) {
		encoded[i] = (i < nbChars)
				? Base32hexAlphabet[(bits >> (35 - 5 * i)) & 0x1F]
				: PadCharacter;
	}

	frame.write(wrapMemory(encoded));

	return frame;
}


/// Decode one 8-character block into up to 5 bytes.
Result<Base32HexDecoderFrame, Error>
decodeBlock(MemoryView block) noexcept {
	if (block.size() != Base32hexDecoder::BlockSize) {
		return makeError(BasicError::InvalidInput, "Base32hexDecoder: incomplete block");
	}

	// Padding is only allowed at the end of a block.
	auto nbChars = Base32hexDecoder::BlockSize;
	while (nbChars > 0 && block[nbChars - 1] == PadCharacter) {
		--nbChars;
	}

	auto const nbBytes = decodedBytes(nbChars);
	if (nbBytes == 0) {
		return makeError(BasicError::InvalidInput, "Base32hexDecoder: invalid padding");
	}

	uint64 bits = 0;
	for (size_type i = 0; i < nbChars; ++i) {
		auto const value = base32hexDigitValue(block[i]);
		if (!value) {
			return makeError(BasicError::InvalidInput, "Base32hexDecoder: invalid character");
		}

		bits = (bits << 5) | *value;
	}
	bits <<= 5 * (Base32hexDecoder::BlockSize - nbChars);

	byte decoded[Base32hexEncoder::BlockSize];
	for (size_type i = 0; i < nbBytes; ++i) {
		decoded[i] = static_cast<byte>(bits >> (32 - 8 * i));
	}

	auto frame = Base32HexDecoderFrame{};
	frame.write(wrapMemory(decoded, nbBytes));

	return Ok(frame);
}

}  // anonymous namespace


Base32hexEncoder::size_type
Base32hexEncoder::encodedSize(size_type len) noexcept {
	return Base32hexDecoder::BlockSize * ((len + BlockSize - 1) / BlockSize);
}


Result<void, Error>
Base32hexEncoder::write(MemoryView src) {
	auto& dest = writer();
	auto const srcSize = src.size();
	for (size_type i = 0; i < srcSize; i += BlockSize) {
		if (auto res = dest.write(encodeBlock(src.slice(i, i + BlockSize))); !res) {
			return res;
		}
	}

	return Ok();
}


Base32hexDecoder::size_type
Base32hexDecoder::decodedSize(MemoryView data) noexcept {
	auto const dataSize = data.size();
	size_type nbPads = 0;
	while (nbPads < dataSize && data[dataSize - 1 - nbPads] == PadCharacter) {
		++nbPads;
	}

	return ((dataSize - nbPads) * 5) / 8;
}


Result<void, Error>
Base32hexDecoder::write(MemoryView src) {
	auto const srcSize = src.size();
	if (srcSize % BlockSize != 0) {
		return makeError(BasicError::InvalidInput, "Base32hexDecoder::write(): input size must be a multiple of 8");
	}

	auto& dest = writer();
	for (size_type i = 0; i < srcSize; i += BlockSize) {
		auto maybeFrame = decodeBlock(src.slice(i, i + BlockSize));
		if (!maybeFrame) {
			return maybeFrame.moveError();
		}

		auto const& frame = *maybeFrame;
		auto const isLastBlock = (i + BlockSize == srcSize);
		if (!isLastBlock && frame.size() < Base32hexEncoder::BlockSize) {
			return makeError(BasicError::InvalidInput, "Base32hexDecoder::write(): padding before the end of input");
		}

		if (auto res = dest.write(frame); !res) {
			return res;
		}
	}

	return Ok();
}


Base32hexEncodingIterator&
Base32hexEncodingIterator::operator++ () noexcept {
	_index = std::min(_index + Base32hexEncoder::BlockSize, _range.size());

	return *this;
}


Base32HexEncoderFrame
Base32hexEncodingIterator::operator* () const {
	return encodeBlock(_range.slice(_index, _index + Base32hexEncoder::BlockSize));
}


Base32hexDecodingIterator&
Base32hexDecodingIterator::operator++ () noexcept {
	_index = std::min(_index + Base32hexDecoder::BlockSize, _range.size());

	return *this;
}


Base32HexDecoderFrame
Base32hexDecodingIterator::operator* () const {
	auto maybeFrame = decodeBlock(_range.slice(_index, _index + Base32hexDecoder::BlockSize));
	if (!maybeFrame) {
		return Base32HexDecoderFrame{};
	}

	return *maybeFrame;
}
