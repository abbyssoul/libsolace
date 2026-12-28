/*
*  Copyright 2016 Ivan Ryabov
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
 * libSolace: Secure Hash Algorithm 2
 *	@file		solace/hashing/sha2.hpp
 *	@brief		Defines a family of cryptographic hash algorithm SHA-2
 ******************************************************************************/
#pragma once
#ifndef SOLACE_HASHING_SHA2_HPP
#define SOLACE_HASHING_SHA2_HPP


#include "solace/byteBuffer.hpp"
#include "solace/hashing/digestAlgorithm.hpp"


namespace Solace {
namespace hashing {

/**
 * Implementation of Sha-2 cryptographic hashing algorithm.
 * This is SHA-256 with 256-bit (32 bytes) digest.
 */
class Sha256 final :
        public HashingAlgorithm {
public:
    using HashingAlgorithm::size_type;

	static constexpr size_t DigestSize = 32;  //!< Bytes of a digest
	using Digest = ByteBuffer<DigestSize>;

    struct State {
        uint32  total[2];
        uint32  state[8];               /*!< intermediate digest state  */
        byte    buffer[64];             /*!< data block being processed */
    };

public:

    using HashingAlgorithm::update;

    Sha256() noexcept;

    /**
     * Get a string name of the hashing algorithm.
     * @return A string name of the hashing algorithm.
     */
	StringView algorithm() const noexcept override;

    /**
     * Get a length of the digest in bytes.
     * @return Length of the digest produced by this algorithm.
     */
	size_type digestLength() const noexcept override;

    /**
     * Update the digest with the given input.
     * @param input A memory view to read data from.
     * @return A reference to self for a fluent interface.
     */
    HashingAlgorithm& update(MemoryView input) override;

	/**
     * Completes the hash computation by performing final operations such as padding.
     * @return An array of bytes representing message digest.
     */
    MessageDigest digest() override;

	/**
	 * Complete the hash computation like digest(), but without allocating memory.
	 * @return The message digest.
	 */
	Digest finish() noexcept;

private:

    State _state;
};


}  // End of namespace hashing
}  // End of namespace Solace
#endif  // SOLACE_HASHING_SHA2_HPP
