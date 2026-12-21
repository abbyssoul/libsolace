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
 *	@file		fuzz/fuzz_path.cpp
 *	@brief		Fuzz Path::parse and check that the printed form of a parsed path parses again.
 ******************************************************************************/
#include "fuzz_common.hpp"  // NOLINT(build/include_subdir)

#include <solace/path.hpp>


extern "C" int
LLVMFuzzerTestOneInput(std::uint8_t const* data, std::size_t size) {
	if (size > fuzz::MaxInputSize) {
		return -1;
	}

	auto maybePath = Solace::Path::parse(fuzz::asString(data, size));
	if (!maybePath) {
		return 0;
	}

	// Note: parse(toString(p)) is not always equal to p: parse() drops only one trailing empty component,
	// so "a//" parses into [a, ""] and prints as "a/". Only check that the printed form parses again.
	auto const& path = *maybePath;
	auto reparsed = Solace::Path::parse(path.toString().view());
	fuzz::check(reparsed.isOk());

	return 0;
}
