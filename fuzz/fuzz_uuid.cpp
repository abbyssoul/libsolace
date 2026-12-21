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
 * libSolace fuzz target
 *	@file		fuzz/fuzz_uuid.cpp
 *	@brief		Fuzz UUID::parse and check that parsed UUIDs round trip through toString().
 ******************************************************************************/
#include "fuzz_common.hpp"  // NOLINT(build/include_subdir)

#include <solace/uuid.hpp>


extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size) {
	if (size > fuzz::MaxInputSize) {
		return -1;
	}

	auto maybeUuid = Solace::UUID::parse(fuzz::asString(data, size));
	if (!maybeUuid) {
		return 0;
	}

	auto const& uuid = *maybeUuid;
	char buffer[Solace::UUID::StringSize];
	auto const text = uuid.toString(Solace::wrapMemory(buffer));
	auto reparsed = Solace::UUID::parse(text);
	fuzz::check(reparsed.isOk());
	fuzz::check(*reparsed == uuid);

	return 0;
}
