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
 * libSolace
 *	@file		solace/hashing/sha3.cpp
 *	@brief		Implementation of SHA-3 hash functions and SHAKE extendable-output functions
 ******************************************************************************/
#include "solace/hashing/sha3.hpp"
#include "solace/byteBuffer.hpp"
#include "solace/array.hpp"
#include "solace/assert.hpp"

using namespace Solace;
using namespace Solace::hashing;


template <size_t DigestBits>
StringView
Sha3Hash<DigestBits>::algorithm() const noexcept {
	if constexpr (DigestBits == 224) {
		return StringLiteral{"SHA3-224"};
	} else if constexpr (DigestBits == 256) {
		return StringLiteral{"SHA3-256"};
	} else if constexpr (DigestBits == 384) {
		return StringLiteral{"SHA3-384"};
	} else {
		return StringLiteral{"SHA3-512"};
	}
}


template <size_t DigestBits>
HashingAlgorithm&
Sha3Hash<DigestBits>::update(MemoryView input) {
	_sponge.absorb(input);

	return (*this);
}


template <size_t DigestBits>
MessageDigest
Sha3Hash<DigestBits>::digest() {
	if (_sponge.isSqueezing()) {
		raiseInvalidStateError("Sha3::digest(): the digest has already been computed");
	}

	auto result = ByteBuffer<DigestSize>{};
	_sponge.squeeze(result.storage());
	result.resetSize(DigestSize);

	return MessageDigest{result.data()};
}


template <size_t SecurityBits>
StringView
ShakeHash<SecurityBits>::algorithm() const noexcept {
	if constexpr (SecurityBits == 128) {
		return StringLiteral{"SHAKE128"};
	} else {
		return StringLiteral{"SHAKE256"};
	}
}


template <size_t SecurityBits>
HashingAlgorithm&
ShakeHash<SecurityBits>::update(MemoryView input) {
	_sponge.absorb(input);

	return (*this);
}


template <size_t SecurityBits>
MessageDigest
ShakeHash<SecurityBits>::digest() {
	auto output = makeArray<byte>(_digestSize).moveResult();
	_sponge.squeeze(output.view().view());

	return MessageDigest{mv(output)};
}


template class Solace::hashing::Sha3Hash<224>;
template class Solace::hashing::Sha3Hash<256>;
template class Solace::hashing::Sha3Hash<384>;
template class Solace::hashing::Sha3Hash<512>;
template class Solace::hashing::ShakeHash<128>;
template class Solace::hashing::ShakeHash<256>;
