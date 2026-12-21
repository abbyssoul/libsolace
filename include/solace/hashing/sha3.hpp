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
 * libSolace: Secure Hash Algorithm 3, a subset of the cryptographic primitive family Keccak
 *	@file		solace/hashing/sha3.hpp
 *	@brief		SHA-3 hash functions and SHAKE extendable-output functions, as specified by FIPS 202
 ******************************************************************************/
#pragma once
#ifndef SOLACE_HASHING_SHA3_HPP
#define SOLACE_HASHING_SHA3_HPP


#include "solace/hashing/digestAlgorithm.hpp"
#include "solace/hashing/keccak.hpp"


namespace Solace {
namespace hashing {

/**
 * SHA-3 hash function with a digest of DigestBits: one of 224, 256, 384 or 512.
 * Use the aliases Sha3_224, Sha3_256, Sha3_384 and Sha3_512.
 * @note digest() completes the computation: calling update() or digest() after it is an error.
 * Use a new instance to hash another message.
 */
template <size_t DigestBits>
class Sha3Hash final :
		public HashingAlgorithm {
public:
	static_assert(DigestBits == 224 || DigestBits == 256 || DigestBits == 384 || DigestBits == 512,
				  "SHA-3 is defined for 224, 256, 384 and 512-bit digests");

    using HashingAlgorithm::size_type;

    /// Size of the digest in bytes.
    static constexpr size_type DigestSize = DigestBits / 8;

    /// Number of bytes absorbed by each permutation.
    static constexpr size_type Rate = KeccakSponge::StateSize - 2 * DigestSize;

public:

    using HashingAlgorithm::update;

    Sha3Hash() noexcept
		: _sponge{Rate, KeccakSponge::Sha3Suffix}
	{}

    /**
     * Get a string name of the hashing algorithm.
     * @return A string name of the hashing algorithm, such as "SHA3-256".
     */
	StringView algorithm() const noexcept override;

    /**
     * Get a length of the digest in bits.
     * @return Length of the digest produced by this algorithm.
     */
	size_type digestLength() const noexcept override { return DigestBits; }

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

private:

	KeccakSponge _sponge;
};


/**
 * SHAKE extendable-output function with a security level of SecurityBits: 128 or 256.
 * Use the aliases Shake128 and Shake256.
 *
 * The output can have any length. digest() returns the number of bytes chosen at construction;
 * squeeze() streams as much output as needed. Both continue the same output stream, and no more input can be
 * added once output has started.
 */
template <size_t SecurityBits>
class ShakeHash final :
		public HashingAlgorithm {
public:
	static_assert(SecurityBits == 128 || SecurityBits == 256, "SHAKE is defined for 128 and 256-bit security");

    using HashingAlgorithm::size_type;

    /// Number of bytes absorbed or squeezed by each permutation.
    static constexpr size_type Rate = KeccakSponge::StateSize - 2 * (SecurityBits / 8);

    /// Default length of digest() in bytes: twice the security level, which gives the full collision resistance.
    static constexpr size_type DefaultDigestSize = 2 * (SecurityBits / 8);

public:

    using HashingAlgorithm::update;

	/**
	 * Construct a new instance.
	 * @param digestSize Number of bytes digest() returns.
	 */
	explicit ShakeHash(size_type digestSize = DefaultDigestSize) noexcept
		: _sponge{Rate, KeccakSponge::ShakeSuffix}
		, _digestSize{digestSize}
	{}

	/**
	 * Get a string name of the hashing algorithm.
	 * @return A string name of the hashing algorithm, such as "SHAKE128".
	 */
	StringView algorithm() const noexcept override;

	/**
	 * Get a length of the digest in bits.
	 * @return Length of the digest that digest() returns.
	 */
	size_type digestLength() const noexcept override { return _digestSize * 8; }

	/**
	 * Update the digest with the given input.
	 * @param input A memory view to read data from.
	 * @return A reference to self for a fluent interface.
	 * @throws Exception if output has already been produced.
	 */
	HashingAlgorithm& update(MemoryView input) override;

	/**
	 * Produce the next digestLength() / 8 bytes of output.
	 * @return An array of bytes representing message digest.
	 */
	MessageDigest digest() override;

	/**
	 * Produce the next dest.size() bytes of output.
	 * @param dest Buffer to fill with output.
	 */
	void squeeze(MutableMemoryView dest) noexcept {
		_sponge.squeeze(dest);
	}

private:

	KeccakSponge	_sponge;
	size_type		_digestSize;
};


extern template class Sha3Hash<224>;
extern template class Sha3Hash<256>;
extern template class Sha3Hash<384>;
extern template class Sha3Hash<512>;
extern template class ShakeHash<128>;
extern template class ShakeHash<256>;

using Sha3_224 = Sha3Hash<224>;
using Sha3_256 = Sha3Hash<256>;
using Sha3_384 = Sha3Hash<384>;
using Sha3_512 = Sha3Hash<512>;

/// SHA3-256, the default SHA-3 hash function.
using Sha3 = Sha3_256;

using Shake128 = ShakeHash<128>;
using Shake256 = ShakeHash<256>;

}  // End of namespace hashing
}  // End of namespace Solace
#endif  // SOLACE_HASHING_SHA3_HPP
