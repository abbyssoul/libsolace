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
 * libSolace: Base32 encoder/decoder.
 *	@file		solace/base32.hpp
 *	@brief		Base32 encoder/decoder classes
 ******************************************************************************/
#pragma once
#ifndef SOLACE_BASE32_HPP
#define SOLACE_BASE32_HPP

#include "solace/encoder.hpp"


namespace Solace {

// Encoding frame for base32 is 8 characters in size
using Base32HexEncoderFrame = EncoderFrame<8>;

// Decoding frame for base32 is up to 5 bytes in size
using Base32HexDecoderFrame = EncoderFrame<5>;


/**
 * Encoder: RFC 4648 Encoding with Extended Hex Alphabet
 * Encoder is a wrapper around ByteWriter that
 * encodes bytes using Base32hex encoding before writing them into destination buffer.
 */
struct Base32hexEncoder final : public Encoder {
	using Encoder::size_type;
	using Encoder::Encoder;
	using Encoder::write;

	static constexpr size_type BlockSize = 5;

	static size_type encodedSize(size_type len) noexcept;

	size_type encodedSize(MemoryView data) const override {
		return encodedSize(data.size());
	}

	Result<void, Error>
	write(MemoryView src) override;
};


/**
 * Decoder: RFC 4648 Encoding with Extended Hex Alphabet
 * It is a wrapper around ByteWriter that
 * decodes bytes using Base32hex before writing them into destination buffer.
 *
 * Input must be a whole number of 8-character blocks. Padding ('=') is only allowed at the end of the last block.
 * Decoding stops at the first invalid block: blocks before it are written to the destination.
 */
struct Base32hexDecoder final : public Encoder {
	using Encoder::size_type;
	using Encoder::Encoder;
	using Encoder::write;

	static constexpr size_type BlockSize = 8;

	/**
	 * Get the number of bytes the given encoded data decodes into.
	 * @param data Encoded data.
	 * @return Number of decoded bytes, assuming the data is valid.
	 */
	static size_type decodedSize(MemoryView data) noexcept;

	size_type encodedSize(MemoryView data) const override {
		return decodedSize(data);
	}

	Result<void, Error>
	write(MemoryView src) override;
};


struct Base32hexEncodingIterator
		: public EncodingIterator {

	using EncodingIterator::EncodingIterator;

	Base32hexEncodingIterator& operator++ () noexcept;
	Base32HexEncoderFrame operator* () const;
};


using Base32hexEncoderIterable = IterableHelper_<Base32hexEncodingIterator>;

inline
auto base32hexEncode(MemoryView src) noexcept {
	return Base32hexEncoderIterable{src};
}


/**
 * Iterator over decoded Base32hex blocks.
 * Each step decodes one 8-character block. An invalid or incomplete block decodes into an empty frame.
 */
struct Base32hexDecodingIterator
		: public EncodingIterator {

	using EncodingIterator::EncodingIterator;

	Base32hexDecodingIterator& operator++ () noexcept;
	Base32HexDecoderFrame operator* () const;
};


using Base32hexDecoderIterable = IterableHelper_<Base32hexDecodingIterator>;

inline
auto base32hexDecode(MemoryView src) noexcept {
	return Base32hexDecoderIterable{src};
}



}  // End of namespace Solace
#endif  // SOLACE_BASE32_HPP
