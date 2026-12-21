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
 * libSolace
 *	@file		hashing/blockHash.hpp
 *	@brief		Private: input buffering and padding shared by the 64-byte block hashes (MD5, SHA-1, SHA-256).
 ******************************************************************************/
#pragma once
#ifndef SOLACE_HASHING_BLOCKHASH_HPP
#define SOLACE_HASHING_BLOCKHASH_HPP

#include "solace/types.hpp"
#include "solace/libsolace_config.hpp"
#include "solace/details/byteOrder.hpp"

#include <cstring>  // memcpy


namespace Solace {
namespace hashing {
namespace block {

//! Size of the message block the compression function consumes.
inline constexpr uint32 BlockSize = 64;


/**
 * Feed input to a block hash. Complete blocks go to `process` straight from the input; a trailing partial block waits
 * in `buffer` until more input arrives.
 * @param count Number of bytes hashed so far, as a 64-bit count kept in two 32-bit words (low word first).
 */
template <typename Process>
SOLACE_NO_SANITIZE("unsigned-integer-overflow")
void
bufferBlocks(uint32 (&count)[2], byte (&buffer)[BlockSize],
			 byte const* input, uint64 length, Process&& process) noexcept {
	if (length == 0) {
		return;
	}

	auto const buffered = count[0] & (BlockSize - 1);

	auto const lengthLow = static_cast<uint32>(length);
	count[0] += lengthLow;
	count[1] += static_cast<uint32>(length >> 32) + ((count[0] < lengthLow) ? 1 : 0);

	if (buffered != 0) {
		auto const fill = BlockSize - buffered;
		if (length < fill) {
			std::memcpy(buffer + buffered, input, static_cast<size_t>(length));
			return;
		}

		std::memcpy(buffer + buffered, input, fill);
		process(buffer);
		input += fill;
		length -= fill;
	}

	for (; length >= BlockSize; input += BlockSize, length -= BlockSize) {
		process(input);
	}

	if (length > 0) {
		std::memcpy(buffer, input, static_cast<size_t>(length));
	}
}


/**
 * Finish a block hash: feed the 0x80 padding and the message length in bits to `update`.
 * @tparam BigEndian Byte order of the length field: big-endian for SHA, little-endian for MD5.
 */
template <bool BigEndian, typename Update>
void
appendPaddingAndLength(uint32 const (&count)[2], Update&& update) noexcept {
	// Capture everything from count before update() changes it.
	uint32 const bitsHigh = (count[0] >> 29) | (count[1] << 3);
	uint32 const bitsLow  = (count[0] << 3);
	uint32 const buffered = count[0] & (BlockSize - 1);

	byte length[8];
	if constexpr (BigEndian) {
		details::storeBE(length, bitsHigh);
		details::storeBE(length + 4, bitsLow);
	} else {
		details::storeLE(length, bitsLow);
		details::storeLE(length + 4, bitsHigh);
	}

	static constexpr byte Padding[BlockSize] = {0x80};
	update(Padding, (buffered < 56) ? (56 - buffered) : (120 - buffered));
	update(length, sizeof(length));
}


/// Serialise state words into a digest buffer.
template <bool BigEndian, size_t N>
void
storeWords(byte* dest, uint32 const (&words)[N]) noexcept {
	for (size_t i = 0; i < N; ++i) {
		if constexpr (BigEndian) {
			details::storeBE(dest + 4 * i, words[i]);
		} else {
			details::storeLE(dest + 4 * i, words[i]);
		}
	}
}

}  // namespace block
}  // namespace hashing
}  // namespace Solace
#endif  // SOLACE_HASHING_BLOCKHASH_HPP
