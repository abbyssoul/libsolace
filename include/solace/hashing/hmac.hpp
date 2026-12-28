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
 * libSolace: Keyed hash that proves who wrote a message
 *	@file		solace/hashing/hmac.hpp
 ******************************************************************************/
#pragma once
#ifndef SOLACE_HASHING_HMAC_HPP
#define SOLACE_HASHING_HMAC_HPP

#include "solace/hashing/sha2.hpp"
#include "solace/memoryView.hpp"


namespace Solace {
namespace hashing {

/**
 * HMAC-SHA256 (RFC 2104) with a prepared key.
 *
 * The key is hashed once, on construction, so keep the object for all messages with the same key. It never allocates.
 * All methods are const and any number of threads can call them at the same time.
 * @note The object can stand for the key: whoever reads its memory can sign messages.
 */
class HmacSha256 {
public:
	static constexpr size_t TagSize = Sha256::DigestSize;  //!< Bytes of a tag
	using Tag = Sha256::Digest;

	/// @param key Secret of any length. It is not needed after this call.
	explicit HmacSha256(MemoryView key) noexcept;

	/// @return Tag that only somebody with the key can make for this message.
	Tag sign(MemoryView message) const noexcept;

	/**
	 * Check the tag of a message. The time that this takes does not tell how much of a wrong tag was right.
	 * @return True if the tag is complete, and was made with the same key for this message.
	 */
	bool verify(MemoryView message, MemoryView tag) const noexcept;

private:
	Sha256 _inner{};
	Sha256 _outer{};
};

}  // End of namespace hashing
}  // End of namespace Solace
#endif  // SOLACE_HASHING_HMAC_HPP
