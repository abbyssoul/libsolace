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
 * libSolace: Keccak sponge, the construction behind SHA-3 and SHAKE
 *	@file		solace/hashing/keccak.hpp
 *	@brief		Keccak-f[1600] sponge as specified by FIPS 202
 ******************************************************************************/
#pragma once
#ifndef SOLACE_HASHING_KECCAK_HPP
#define SOLACE_HASHING_KECCAK_HPP

#include "solace/types.hpp"
#include "solace/memoryView.hpp"
#include "solace/mutableMemoryView.hpp"


namespace Solace {
namespace hashing {

/**
 * Keccak-f[1600] sponge: the state shared by the SHA-3 hash functions and the SHAKE extendable-output functions.
 *
 * The sponge first absorbs input, then squeezes output. The first squeeze pads the input with the domain
 * suffix and the pad10*1 rule; after that no more input can be absorbed.
 *
 * Invariants:
 *  - rate() is a multiple of 8 less than StateSize: the number of bytes absorbed or squeezed per permutation.
 *  - The state holds its bytes in little-endian order within each 64-bit lane, on any platform.
 */
class KeccakSponge {
public:
	using size_type = MemoryView::size_type;

	/// Number of lanes of 64 bits in the Keccak-f[1600] state.
	static constexpr size_type NbLanes = 25;

	/// Size of the state in bytes.
	static constexpr size_type StateSize = NbLanes * 8;

	/// Domain suffix of the SHA-3 hash functions: the bits '01'.
	static constexpr byte Sha3Suffix = 0x06;

	/// Domain suffix of the SHAKE extendable-output functions: the bits '1111'.
	static constexpr byte ShakeSuffix = 0x1F;

	/**
	 * Construct an empty sponge.
	 * @param rate Number of bytes absorbed per permutation: StateSize less twice the security level in bytes.
	 * Must be a multiple of 8 less than StateSize.
	 * @param domainSuffix Bits that separate the functions built on the sponge, such as Sha3Suffix.
	 */
	constexpr KeccakSponge(size_type rate, byte domainSuffix) noexcept
		: _rate{rate}
		, _domainSuffix{domainSuffix}
	{}

	/// @return Number of bytes absorbed or squeezed per permutation.
	constexpr size_type rate() const noexcept { return _rate; }

	/// @return True once output has been squeezed: no more input can be absorbed.
	constexpr bool isSqueezing() const noexcept { return _squeezing; }

	/**
	 * Absorb the given input into the sponge.
	 * @param input Bytes to absorb.
	 * @throws Exception if output has already been squeezed.
	 */
	void absorb(MemoryView input);

	/**
	 * Squeeze output from the sponge, padding the input on the first call.
	 * Consecutive calls continue the same output stream.
	 * @param dest Buffer to fill with output: all of it is written.
	 */
	void squeeze(MutableMemoryView dest) noexcept;

private:
	void finishAbsorbing() noexcept;

	uint64		_lanes[NbLanes]{};
	size_type	_rate;
	size_type	_position{0};		//!< Offset within the rate of the next byte to absorb or squeeze
	byte		_domainSuffix;
	bool		_squeezing{false};
};


/// The Keccak-f[1600] permutation.
void keccakF1600(uint64 (&lanes)[KeccakSponge::NbLanes]) noexcept;

}  // End of namespace hashing
}  // End of namespace Solace
#endif  // SOLACE_HASHING_KECCAK_HPP
