/*
*  Copyright 2026 Ivan Ryabov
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
 * libSolace fuzz targets
 *	@file		fuzz/fuzz_common.hpp
 *	@brief		Helpers shared by the libFuzzer targets.
 ******************************************************************************/
#pragma once
#ifndef SOLACE_FUZZ_COMMON_HPP
#define SOLACE_FUZZ_COMMON_HPP

#include <solace/byteBuffer.hpp>
#include <solace/byteWriter.hpp>
#include <solace/encoder.hpp>
#include <solace/stringView.hpp>

#include <cstddef>
#include <cstdint>


namespace fuzz {

/// Largest input the targets accept. Run libFuzzer with -max_len no greater than this.
constexpr std::size_t MaxInputSize = 4096;

/// Stop with a crash report if a property does not hold.
inline void check(bool condition) {
	if (!condition) {
		__builtin_trap();
	}
}

inline Solace::MemoryView asBytes(std::uint8_t const* data, std::size_t size) {
	return Solace::wrapMemory(data, static_cast<Solace::MemoryView::size_type>(size));
}

inline Solace::StringView asString(std::uint8_t const* data, std::size_t size) {
	return Solace::StringView{reinterpret_cast<char const*>(data), static_cast<Solace::StringView::size_type>(size)};
}


/**
 * Check an encoder/decoder pair on arbitrary input:
 *  - decoding arbitrary input never reads or writes out of bounds, and never writes more than decodedSize();
 *  - every decoding iterator frame is at most the frame capacity;
 *  - encoding arbitrary bytes and decoding the result gives back the original bytes.
 */
template <typename Encoder, typename Decoder, typename DecodeIterable>
void checkCodec(Solace::MemoryView input, DecodeIterable decodedFrames) {
	// Decode arbitrary input. Encoded data is never shorter than the data it decodes into.
	{
		auto decoded = Solace::ByteBuffer<MaxInputSize>{};
		auto writer = Solace::ByteWriter{decoded};
		auto decoder = Decoder{writer};
		if (decoder.write(input)) {
			check(decoded.size() == decoder.encodedSize(input));  // A decoder's encodedSize() is its decoded size
		}
	}

	for (auto const& frame : decodedFrames) {
		check(frame.size() <= frame.capacity());
	}

	// Round trip: decode(encode(input)) == input
	auto encoded = Solace::ByteBuffer<4 * MaxInputSize>{};
	{
		auto writer = Solace::ByteWriter{encoded};
		check(static_cast<bool>(Encoder{writer}.write(input)));
		check(encoded.size() == Encoder::encodedSize(input.size()));
	}

	auto roundTrip = Solace::ByteBuffer<MaxInputSize>{};
	{
		auto writer = Solace::ByteWriter{roundTrip};
		check(static_cast<bool>(Decoder{writer}.write(encoded.data())));
	}
	check(roundTrip.data() == input);
}

}  // namespace fuzz

#endif  // SOLACE_FUZZ_COMMON_HPP
