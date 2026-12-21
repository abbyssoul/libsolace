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
 * libSolace: Base16 encoder/decoder.
 *	@file		solace/base16.hpp
 *	@brief		Base16 encoder/decoder classes
 ******************************************************************************/
#pragma once
#ifndef SOLACE_BASE16_HPP
#define SOLACE_BASE16_HPP

#include "solace/encoder.hpp"
#include "solace/posixErrorDomain.hpp"

namespace Solace {

// Encoding frame for base16 is 2 bytes in size
using Base16EncoderFrame = EncoderFrame<2>;

// Decoding frame for base16 is 1 bytes in size
using Base16DecoderFrame = EncoderFrame<1>;


/**
 * Decode a pair of hex digits into a byte. Digits may be upper or lower case.
 * @param high Hex digit of the high nibble.
 * @param low Hex digit of the low nibble.
 * @return Decoded byte, or an error if either character is not a hex digit.
 */
Result<byte, Error>
base16DecodeByte(byte high, byte low) noexcept;


/**
 * RFC-4648 compatible Base16 encoder.
 * Base16 encoder is a wrapper around ByteWriter that
 * encodes bytes using base16 before writing them into destanation buffer.
 */
struct Base16Encoder final : public Encoder {
    using Encoder::size_type;
	using Encoder::Encoder;

	static constexpr size_type BlockSize = 1;

	static size_type encodedSize(size_type len) noexcept;

	size_type encodedSize(MemoryView data) const override {
		return encodedSize(data.size());
	}

    Result<void, Error>
	write(MemoryView src) override;
};


struct Base16EncodingIterator
		: public EncodingIterator {

	using EncodingIterator::EncodingIterator;

	Base16EncodingIterator& operator++ () noexcept;
	Base16EncoderFrame operator* () const;
};


using Base16EncoderIterable = IterableHelper_<Base16EncodingIterator>;

inline
auto base16Encode(MemoryView src) noexcept {
	return Base16EncoderIterable{src};
}


/**
 * RFC-4648 compatible Base16 decoder.
 * Base16 decoder is a wrapper around ByteWriter that
 * decodes bytes using base16 before writing them into destanation buffer.
 */
struct Base16Decoder final
		: public Encoder {
    using Encoder::size_type;
	using Encoder::Encoder;

	static constexpr size_type BlockSize = 2;

	static size_type decodedSize(size_type len) noexcept;

	size_type encodedSize(MemoryView data) const override {
		return decodedSize(data.size());
	}

    Result<void, Error>
	write(MemoryView src) override;
};


struct Base16DecodingIterator final
		: public EncodingIterator {

	using EncodingIterator::EncodingIterator;

	Base16DecodingIterator& operator++ () noexcept;
	Base16DecoderFrame operator* () const;
};


using Base16DecoderIterable = IterableHelper_<Base16DecodingIterator>;

inline
constexpr auto base16Decode(MemoryView src) noexcept {
	return Base16DecoderIterable{src};
}

inline
auto tryBase16Decode(MemoryView src) noexcept -> Result<Base16DecoderIterable, Error> {
	if (src.size() % 2 != 0) {
		return makeError(BasicError::InvalidInput, "tryBase16Decode");
	}

	return Ok(Base16DecoderIterable{src});
}

}  // End of namespace Solace
#endif  // SOLACE_BASE16_HPP
