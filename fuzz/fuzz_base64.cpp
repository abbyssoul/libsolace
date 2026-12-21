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
 *	@file		fuzz/fuzz_base64.cpp
 *	@brief		Fuzz the Base64 decoders (standard and URL-safe) and check encode/decode round trips.
 ******************************************************************************/
#include "fuzz_common.hpp"  // NOLINT(build/include_subdir)

#include <solace/base64.hpp>


extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size) {
	if (size > fuzz::MaxInputSize) {
		return -1;
	}

	auto const input = fuzz::asBytes(data, size);
	fuzz::checkCodec<Solace::Base64Encoder, Solace::Base64Decoder>(input, Solace::base64Decode(input));
	fuzz::checkCodec<Solace::Base64UrlEncoder, Solace::Base64UrlDecoder>(input, Solace::base64UrlDecode(input));

	return 0;
}
