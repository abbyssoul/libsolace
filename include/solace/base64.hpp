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
 * libSolace: Base64 encoder/decoder
 *	@file		solace/base64.hpp
 *	@brief		Base64 encoder/decoder classes
 ******************************************************************************/
#pragma once
#ifndef SOLACE_BASE64_HPP
#define SOLACE_BASE64_HPP

#include "solace/encoder.hpp"

namespace Solace {

// Encoding frame for base64 is up to 4 bytes in size
using Base64EncoderFrame = EncoderFrame<4>;

// Decoding frame for base64 is up to 3 bytes in size
using Base64DecoderFrame = EncoderFrame<3>;


/**
 * RFC-4648 compatible Base64 encoder.
 * Encoder is a wrapper around ByteWriter that
 * encodes bytes using Base64 before writing them into destination buffer.
 */
struct Base64Encoder : public Encoder {
    using Encoder::size_type;
	using Encoder::Encoder;
	using Encoder::write;

	static constexpr size_type BlockSize = 3;

	static size_type encodedSize(size_type len) noexcept;

	size_type encodedSize(MemoryView data) const override {
        return encodedSize(data.size());
    }

    Result<void, Error>
	write(MemoryView src) override;
};


/**
 * URL safe variant of Base64 encoder.
 */
struct Base64UrlEncoder final : public Base64Encoder {
	using Encoder::write;
	using Base64Encoder::size_type;
	using Base64Encoder::encodedSize;
	using Base64Encoder::Base64Encoder;

	Result<void, Error>
	write(MemoryView src) override;
};


/**
 * RFC-4648 compatible Base64 decoder.
 * Input must be a whole number of 4-character blocks. Padding ('=') is only allowed at the end of the last block.
 * Decoding stops at the first invalid block: blocks before it are written to the destination.
 */
struct Base64Decoder : public Encoder {
    using Encoder::size_type;
	using Encoder::Encoder;
	using Encoder::write;

	static constexpr size_type BlockSize = 4;

	/**
	 * Get the number of bytes the given encoded data decodes into.
	 * @param data Encoded data.
	 * @return Number of decoded bytes, or 0 if the data is not a whole number of blocks.
	 */
	static size_type decodedSize(MemoryView data) noexcept;

	size_type encodedSize(MemoryView data) const override {
		return decodedSize(data);
	}

    Result<void, Error>
	write(MemoryView src) override;
};


/**
 * URL safe variant of Base64 decoder.
 */
struct Base64UrlDecoder final : public Base64Decoder {
	using Encoder::write;
	using Base64Decoder::size_type;

    using Base64Decoder::decodedSize;
    using Base64Decoder::encodedSize;

	using Base64Decoder::Base64Decoder;

    Result<void, Error>
	write(MemoryView src) override;
};



struct Base64EncodingIterator final
		: public EncodingIterator {

	using EncodingIterator::EncodingIterator;

	Base64EncodingIterator& operator++ () noexcept;
	Base64EncoderFrame operator* () const;
};


using Base64EncoderIterable = IterableHelper_<Base64EncodingIterator>;

inline
auto base64Encode(MemoryView src) noexcept {
	return Base64EncoderIterable{src};
}

struct Base64UrlEncodingIterator final
		: public EncodingIterator {

	using EncodingIterator::EncodingIterator;

	Base64UrlEncodingIterator& operator++ () noexcept;
	Base64EncoderFrame operator* () const;
};


using Base64UrlEncoderIterable = IterableHelper_<Base64UrlEncodingIterator>;

inline
auto base64UrlEncode(MemoryView src) noexcept {
	return Base64UrlEncoderIterable{src};
}



/**
 * Iterator over decoded Base64 blocks.
 * Each step decodes one 4-character block. An invalid or incomplete block decodes into an empty frame.
 */
struct Base64DecodingIterator final
		: public EncodingIterator {

	using EncodingIterator::EncodingIterator;

	Base64DecodingIterator& operator++ () noexcept;
	Base64DecoderFrame operator* () const;
};


using Base64DecoderIterable = IterableHelper_<Base64DecodingIterator>;

inline
auto base64Decode(MemoryView src) noexcept {
	return Base64DecoderIterable{src};
}



struct Base64UrlDecodingIterator final
		: public EncodingIterator {

	using EncodingIterator::EncodingIterator;

	Base64UrlDecodingIterator& operator++ () noexcept;
	Base64DecoderFrame operator* () const;
};


using Base64UrlDecoderIterable = IterableHelper_<Base64UrlDecodingIterator>;

inline
auto base64UrlDecode(MemoryView src) noexcept {
	return Base64UrlDecoderIterable{src};
}


}  // End of namespace Solace
#endif  // SOLACE_BASE64_HPP
