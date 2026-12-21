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
 *	@file		solace/hashing/messageDigest.cpp
 *	@brief		Implementation of MessageDigest class
 ******************************************************************************/
#include "solace/hashing/messageDigest.hpp"

#include "solace/base16.hpp"
#include "solace/memoryManager.hpp"


using namespace Solace;
using namespace Solace::hashing;



MessageDigest::MessageDigest(MemoryView viewBytes)
	: _storage{makeArray<byte>(viewBytes.size(), viewBytes.begin()).moveResult()}
{ }


String
MessageDigest::toString() const {
	auto maybeBuffer = getSystemHeapMemoryManager().allocate(Base16Encoder::encodedSize(size()));
	if (!maybeBuffer) {
		return String{};
	}

	// Encode straight into the string's storage, which the string then takes over.
	auto buffer = maybeBuffer.moveResult();
	auto writer = ByteWriter{buffer};
	auto encoder = Base16Encoder{writer};
	if (!encoder.write(_storage.view().view())) {
		return String{};
	}

	auto const length = narrow_cast<String::size_type>(writer.position());
	return String{mv(buffer), length};
}
