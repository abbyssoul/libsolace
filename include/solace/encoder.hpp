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
 * libSolace: Encoder/decoder base class
 *	@file		solace/encoder.hpp
 *	@brief		Base class for decoder/encoder.
 ******************************************************************************/
#pragma once
#ifndef SOLACE_ENCODER_HPP
#define SOLACE_ENCODER_HPP

#include "solace/byteWriter.hpp"

#include <initializer_list>

namespace Solace {

/**
 * Base class for encoders / decoders.
 * Encoder is a wrapper around ByteWriter sink,
 * that transform data before writing it into the destination buffer.
 */
struct Encoder {
	using size_type = ByteWriter::size_type;

	virtual ~Encoder();

	/**
	 * Construct a new instance of encoder that will output transformed output into dect buffer.
	 * @param dest Destination buffer to write transformed data to.
	 */
	constexpr Encoder(ByteWriter& dest) noexcept
		: _sink{&dest} {}

	/**
	 * Get a reference to the writer / sinc.
	 * @return A reference to the destination write / sinc.
	 */
	constexpr ByteWriter& writer() const noexcept { return (*_sink); }

	/**
	 * Transform and write string into the writer sync.
	 * @param data [in] String to be encoded and written.
	 */
	Result<void, Error> write(StringView data) { return write(data.view()); }


	/**
	 * Estimate the storage size for transformed data.
	 * @param data Source data to transform.
	 * @return Size in bytes of storage necessary for transformed data.
	 */
	virtual size_type encodedSize(MemoryView data) const = 0;

	/**
	 * Transform given data and write transformed output into the dest buffer.
	 * @param data [in] Memory chunk to transform.
	 */
	virtual Result<void, Error> write(MemoryView data) = 0;

private:
	ByteWriter* _sink;  //!< Data sink to write transformed data to.
};


template <size_t N>
struct EncoderFrame : public ByteBuffer<N> {
	using ByteBufferN = ByteBuffer<N>;
	using ByteBufferN::ByteBufferN;

	EncoderFrame<N>& operator= (std::initializer_list<byte> data) noexcept {
		ByteBuffer<N>::write(data);

		return *this;
	}

	/** Get string view of the frame data */
	StringView view() const noexcept { return StringView{ByteBuffer<N>::data()}; }
};


struct EncodingIterator {

	constexpr EncodingIterator(MemoryView range) noexcept
		: EncodingIterator{range, 0} {}

	constexpr EncodingIterator(MemoryView range, MemoryView::size_type offset) noexcept
		: _range{range}
		, _index{offset} {}

	bool operator!=(EncodingIterator const& other) const noexcept { return (_index != other._index); }

	bool operator==(EncodingIterator const& other) const noexcept { return (_index == other._index); }

protected:
	MemoryView			  _range;
	MemoryView::size_type _index;
};


template <typename I>
struct IterableHelper_ {
	MemoryView src;

	auto begin() const noexcept { return I{src, 0}; }
	auto end() const noexcept { return I{src, src.size()}; }
};

}  // End of namespace Solace
#endif  // SOLACE_ENCODER_HPP
