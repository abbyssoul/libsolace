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
 *	@file		base64.cpp
 *	@brief		Implementation of Base64 encoder and decoder.
 ******************************************************************************/
#include "solace/base64.hpp"
#include "solace/posixErrorDomain.hpp"

#include <algorithm>  // std::min


using namespace Solace;


namespace /* anonymous */ {

using size_type = Encoder::size_type;

constexpr byte PadCharacter = '=';
constexpr byte Base64Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
constexpr byte Base64UrlAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

/// Number of significant characters in an encoded block, indexed by the number of source bytes [0, 3].
constexpr size_type EncodedChars[] = {0, 2, 3, 4};


/**
 * Get the value of a Base64 digit.
 * @param c Character to decode.
 * @param alphabet Alphabet of the encoding. Only the last two characters differ between variants.
 * @return Value of the digit, or none if the character is not in the alphabet.
 */
Optional<byte>
base64DigitValue(byte c, byte const alphabet[]) noexcept {
	if (c >= 'A' && c <= 'Z') {
		return static_cast<byte>(c - 'A');
	}
	if (c >= 'a' && c <= 'z') {
		return static_cast<byte>(c - 'a' + 26);
	}
	if (c >= '0' && c <= '9') {
		return static_cast<byte>(c - '0' + 52);
	}
	if (c == alphabet[62]) {
		return static_cast<byte>(62);
	}
	if (c == alphabet[63]) {
		return static_cast<byte>(63);
	}

	return none;
}


/// Encode up to 3 bytes into one 4-character block, padded with '='.
Base64EncoderFrame
encodeBlock(MemoryView block, byte const alphabet[]) noexcept {
	auto frame = Base64EncoderFrame{};
	auto const blockSize = block.size();
	if (blockSize == 0) {
		return frame;
	}

	// Pack the block into the top 24 bits.
	uint32 bits = 0;
	for (auto const value : block) {
		bits = (bits << 8) | value;
	}
	bits <<= 8 * (Base64Encoder::BlockSize - blockSize);

	byte encoded[Base64Decoder::BlockSize];
	auto const nbChars = EncodedChars[blockSize];
	for (size_type i = 0; i < Base64Decoder::BlockSize; ++i) {
		encoded[i] = (i < nbChars)
				? alphabet[(bits >> (18 - 6 * i)) & 0x3F]
				: PadCharacter;
	}

	frame.write(wrapMemory(encoded));

	return frame;
}


/// Decode one 4-character block into up to 3 bytes.
Result<Base64DecoderFrame, Error>
decodeBlock(MemoryView block, byte const alphabet[]) noexcept {
	if (block.size() != Base64Decoder::BlockSize) {
		return makeError(BasicError::InvalidInput, "Base64Decoder: incomplete block");
	}

	// Padding is only allowed at the end of a block: one or two '=' characters.
	auto nbChars = Base64Decoder::BlockSize;
	while (nbChars > 0 && block[nbChars - 1] == PadCharacter) {
		--nbChars;
	}

	if (nbChars < 2) {
		return makeError(BasicError::InvalidInput, "Base64Decoder: invalid padding");
	}

	uint32 bits = 0;
	for (size_type i = 0; i < nbChars; ++i) {
		auto const value = base64DigitValue(block[i], alphabet);
		if (!value) {
			return makeError(BasicError::InvalidInput, "Base64Decoder: invalid character");
		}

		bits = (bits << 6) | *value;
	}
	bits <<= 6 * (Base64Decoder::BlockSize - nbChars);

	auto const nbBytes = nbChars - 1;
	byte decoded[Base64Encoder::BlockSize];
	for (size_type i = 0; i < nbBytes; ++i) {
		decoded[i] = static_cast<byte>(bits >> (16 - 8 * i));
	}

	auto frame = Base64DecoderFrame{};
	frame.write(wrapMemory(decoded, nbBytes));

	return Ok(frame);
}


Result<void, Error>
encodeInto(ByteWriter& dest, MemoryView src, byte const alphabet[]) {
	auto const srcSize = src.size();
	for (size_type i = 0; i < srcSize; i += Base64Encoder::BlockSize) {
		if (auto res = dest.write(encodeBlock(src.slice(i, i + Base64Encoder::BlockSize), alphabet)); !res) {
			return res;
		}
	}

	return Ok();
}


Result<void, Error>
decodeInto(ByteWriter& dest, MemoryView src, byte const alphabet[]) {
	auto const srcSize = src.size();
	if (srcSize % Base64Decoder::BlockSize != 0) {
		return makeError(BasicError::InvalidInput, "Base64Decoder::write(): input size must be a multiple of 4");
	}

	for (size_type i = 0; i < srcSize; i += Base64Decoder::BlockSize) {
		auto maybeFrame = decodeBlock(src.slice(i, i + Base64Decoder::BlockSize), alphabet);
		if (!maybeFrame) {
			return maybeFrame.moveError();
		}

		auto const& frame = *maybeFrame;
		auto const isLastBlock = (i + Base64Decoder::BlockSize == srcSize);
		if (!isLastBlock && frame.size() < Base64Encoder::BlockSize) {
			return makeError(BasicError::InvalidInput, "Base64Decoder::write(): padding before the end of input");
		}

		if (auto res = dest.write(frame); !res) {
			return res;
		}
	}

	return Ok();
}


Base64DecoderFrame
decodeBlockOrEmpty(MemoryView block, byte const alphabet[]) noexcept {
	auto maybeFrame = decodeBlock(block, alphabet);
	if (!maybeFrame) {
		return Base64DecoderFrame{};
	}

	return *maybeFrame;
}

}  // anonymous namespace


Base64Encoder::size_type
Base64Encoder::encodedSize(size_type len) noexcept {
	return Base64Decoder::BlockSize * ((len + BlockSize - 1) / BlockSize);
}


Base64Decoder::size_type
Base64Decoder::decodedSize(MemoryView data) noexcept {
	auto const dataSize = data.size();
	if (dataSize % BlockSize != 0) {
		return 0;
	}

	size_type nbPads = 0;
	while (nbPads < 2 && nbPads < dataSize && data[dataSize - 1 - nbPads] == PadCharacter) {
		++nbPads;
	}

	return (dataSize / BlockSize) * Base64Encoder::BlockSize - nbPads;
}


Result<void, Error>
Base64Encoder::write(MemoryView src) {
	return encodeInto(writer(), src, Base64Alphabet);
}


Result<void, Error>
Base64UrlEncoder::write(MemoryView src) {
	return encodeInto(writer(), src, Base64UrlAlphabet);
}


Result<void, Error>
Base64Decoder::write(MemoryView src) {
	return decodeInto(writer(), src, Base64Alphabet);
}


Result<void, Error>
Base64UrlDecoder::write(MemoryView src) {
	return decodeInto(writer(), src, Base64UrlAlphabet);
}


Base64EncodingIterator&
Base64EncodingIterator::operator++ () noexcept {
	_index = std::min(_index + Base64Encoder::BlockSize, _range.size());

	return *this;
}


Base64EncoderFrame
Base64EncodingIterator::operator* () const {
	return encodeBlock(_range.slice(_index, _index + Base64Encoder::BlockSize), Base64Alphabet);
}


Base64UrlEncodingIterator&
Base64UrlEncodingIterator::operator++ () noexcept {
	_index = std::min(_index + Base64Encoder::BlockSize, _range.size());

	return *this;
}


Base64EncoderFrame
Base64UrlEncodingIterator::operator* () const {
	return encodeBlock(_range.slice(_index, _index + Base64Encoder::BlockSize), Base64UrlAlphabet);
}


Base64DecodingIterator&
Base64DecodingIterator::operator++ () noexcept {
	_index = std::min(_index + Base64Decoder::BlockSize, _range.size());

	return *this;
}


Base64DecoderFrame
Base64DecodingIterator::operator* () const {
	return decodeBlockOrEmpty(_range.slice(_index, _index + Base64Decoder::BlockSize), Base64Alphabet);
}


Base64UrlDecodingIterator&
Base64UrlDecodingIterator::operator++ () noexcept {
	_index = std::min(_index + Base64Decoder::BlockSize, _range.size());

	return *this;
}


Base64DecoderFrame
Base64UrlDecodingIterator::operator* () const {
	return decodeBlockOrEmpty(_range.slice(_index, _index + Base64Decoder::BlockSize), Base64UrlAlphabet);
}
