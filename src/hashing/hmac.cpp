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
 *	@file		solace/hashing/hmac.cpp
 *	@brief		Implementation of HMAC-SHA256
 ******************************************************************************/
#include "solace/hashing/hmac.hpp"

#include "hashing/blockHash.hpp"


using namespace Solace;
using namespace Solace::hashing;


HmacSha256::HmacSha256(MemoryView key) noexcept {
	ByteBuffer<block::BlockSize> padded;
	if (key.size() > block::BlockSize) {
		Sha256 hash;
		hash.update(key);
		padded.write(hash.finish().data());
	} else {
		padded.write(key);
	}

	// The buffer is zero after the key.
	byte innerPad[block::BlockSize];
	byte outerPad[block::BlockSize];
	auto const bytes = padded.storage();
	for (uint32 i = 0; i < block::BlockSize; ++i) {
		innerPad[i] = static_cast<byte>(bytes[i] ^ 0x36U);
		outerPad[i] = static_cast<byte>(bytes[i] ^ 0x5CU);
	}
	_inner.update(wrapMemory(innerPad));
	_outer.update(wrapMemory(outerPad));
}


HmacSha256::Tag
HmacSha256::sign(MemoryView message) const noexcept {
	auto inner = _inner;
	inner.update(message);
	auto const digest = inner.finish();

	auto outer = _outer;
	outer.update(digest.data());

	return outer.finish();
}


bool
HmacSha256::verify(MemoryView message, MemoryView tag) const noexcept {
	if (tag.size() != TagSize) {
		return false;
	}

	auto const expected   = sign(message);
	uint32     difference = 0;
	for (size_t i = 0; i < TagSize; ++i) {
		difference |= static_cast<uint32>(expected[i] ^ tag[i]);
	}

	return difference == 0;
}
