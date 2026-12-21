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
 *	@file		solace/hashing/keccak.cpp
 *	@brief		Implementation of the Keccak-f[1600] sponge
 ******************************************************************************/
#include "solace/hashing/keccak.hpp"
#include "solace/assert.hpp"

using namespace Solace;
using namespace Solace::hashing;


namespace {

constexpr uint32 NbRounds = 24;

/// Round constants of the iota step.
constexpr uint64 RoundConstants[NbRounds] = {
	0x0000000000000001, 0x0000000000008082, 0x800000000000808A, 0x8000000080008000,
	0x000000000000808B, 0x0000000080000001, 0x8000000080008081, 0x8000000000008009,
	0x000000000000008A, 0x0000000000000088, 0x0000000080008009, 0x000000008000000A,
	0x000000008000808B, 0x800000000000008B, 0x8000000000008089, 0x8000000000008003,
	0x8000000000008002, 0x8000000000000080, 0x000000000000800A, 0x800000008000000A,
	0x8000000080008081, 0x8000000000008080, 0x0000000080000001, 0x8000000080008008
};

/// Rotation of each lane by the rho step, in the order the pi step visits the lanes.
constexpr uint32 RotationOffsets[24] = {
	1, 3, 6, 10, 15, 21, 28, 36, 45, 55, 2, 14, 27, 41, 56, 8, 25, 43, 62, 18, 39, 61, 20, 44
};

/// Position each lane moves to in the pi step, starting from lane 1.
constexpr uint32 PiLanes[24] = {
	10, 7, 11, 17, 18, 3, 5, 16, 8, 21, 24, 4, 15, 23, 19, 13, 12, 2, 20, 14, 22, 9, 6, 1
};


constexpr uint64
rotateLeft(uint64 value, uint32 shift) noexcept {
	return (value << shift) | (value >> (64 - shift));
}


/// XOR one byte into the state at the given byte offset.
void
absorbByte(uint64 (&lanes)[KeccakSponge::NbLanes], KeccakSponge::size_type offset, byte value) noexcept {
	lanes[offset / 8] ^= static_cast<uint64>(value) << (8 * (offset % 8));
}


/// Read 8 bytes as a little-endian 64-bit value: compilers turn this into a single load where they can.
uint64
loadLE64(byte const* bytes) noexcept {
	uint64 value = 0;
	for (uint32 i = 0; i < 8; ++i) {
		value |= static_cast<uint64>(bytes[i]) << (8 * i);
	}

	return value;
}

}  // anonymous namespace


void
Solace::hashing::keccakF1600(uint64 (&lanes)[KeccakSponge::NbLanes]) noexcept {
	for (auto const roundConstant : RoundConstants) {
		// Theta: XOR each lane with the parities of two neighbouring columns.
		uint64 columns[5];
		for (uint32 x = 0; x < 5; ++x) {
			columns[x] = lanes[x] ^ lanes[x + 5] ^ lanes[x + 10] ^ lanes[x + 15] ^ lanes[x + 20];
		}
		for (uint32 x = 0; x < 5; ++x) {
			auto const d = columns[(x + 4) % 5] ^ rotateLeft(columns[(x + 1) % 5], 1);
			for (uint32 y = 0; y < KeccakSponge::NbLanes; y += 5) {
				lanes[y + x] ^= d;
			}
		}

		// Rho and pi: rotate each lane and move it to its new position.
		auto current = lanes[1];
		for (uint32 i = 0; i < 24; ++i) {
			auto const target = PiLanes[i];
			auto const next = lanes[target];
			lanes[target] = rotateLeft(current, RotationOffsets[i]);
			current = next;
		}

		// Chi: the only non-linear step, row by row.
		for (uint32 y = 0; y < KeccakSponge::NbLanes; y += 5) {
			uint64 row[5];
			for (uint32 x = 0; x < 5; ++x) {
				row[x] = lanes[y + x];
			}
			for (uint32 x = 0; x < 5; ++x) {
				lanes[y + x] = row[x] ^ (~row[(x + 1) % 5] & row[(x + 2) % 5]);
			}
		}

		// Iota
		lanes[0] ^= roundConstant;
	}
}


void
KeccakSponge::absorb(MemoryView input) {
	if (_squeezing) {
		raiseInvalidStateError("KeccakSponge::absorb(): output has already been squeezed");
	}

	auto data = input.begin();
	auto remaining = input.size();

	// Complete a block that an earlier call started
	while (remaining > 0 && _position != 0) {
		absorbByte(_lanes, _position, *data++);
		--remaining;

		if (++_position == _rate) {
			keccakF1600(_lanes);
			_position = 0;
		}
	}

	// Absorb whole blocks a lane at a time
	for (; remaining >= _rate; remaining -= _rate, data += _rate) {
		for (size_type i = 0; i < _rate / 8; ++i) {
			_lanes[i] ^= loadLE64(data + 8 * i);
		}
		keccakF1600(_lanes);
	}

	// Keep the rest for the next call or the padding
	for (; remaining > 0; --remaining) {
		absorbByte(_lanes, _position++, *data++);
	}
}


void
KeccakSponge::finishAbsorbing() noexcept {
	// Pad with the domain suffix and the pad10*1 rule. The padding always fits in the current block,
	// because absorb() permutes as soon as a block is full.
	absorbByte(_lanes, _position, _domainSuffix);
	absorbByte(_lanes, _rate - 1, 0x80);
	keccakF1600(_lanes);

	_position = 0;
	_squeezing = true;
}


void
KeccakSponge::squeeze(MutableMemoryView dest) noexcept {
	if (!_squeezing) {
		finishAbsorbing();
	}

	auto out = dest.begin();
	for (auto remaining = dest.size(); remaining > 0; --remaining) {
		if (_position == _rate) {
			keccakF1600(_lanes);
			_position = 0;
		}

		*out++ = static_cast<byte>(_lanes[_position / 8] >> (8 * (_position % 8)));
		++_position;
	}
}
