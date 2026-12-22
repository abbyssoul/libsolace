/*
*  Copyright 2018 Ivan Ryabov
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
#include "solace/dialstring.hpp"
#include "solace/posixErrorDomain.hpp"

using namespace Solace;


Result<DialString, Error>
Solace::tryParseDialString(Solace::StringView data) noexcept {
	auto const invalid = [] { return makeError(BasicError::InvalidInput, "tryParseDialString"); };
	if (data.empty()) {
		return invalid();
	}

	auto const split = data.indexOf(':');
	if (!split) {
		return Ok(DialString{kProtocolNone, data, {}});
	}

	auto const protocol = tryParseAtom(data.substring(0, *split).trim());
	if (!protocol) {
		return invalid();
	}

	auto rest = data.substring(*split + 1).trim();
	if (*protocol == kProtocolUnix) {
		// A Unix path may itself contain colons.
		return Ok(DialString{*protocol, rest, {}});
	}

	auto address = StringView{};
	if (rest.startsWith('[')) {
		auto const end = rest.indexOf(']');
		if (!end || *end == 1) {
			return invalid();
		}
		address = rest.substring(1, *end);
		rest	= rest.substring(*end + 1).trim();
		if (address.contains('[') || (!rest.empty() && !rest.startsWith(':'))) {
			return invalid();
		}
	} else {
		auto const delimiter = rest.indexOf(':');
		auto const end		 = delimiter ? *delimiter : rest.size();
		address				 = rest.substring(0, end).trim();
		rest				 = rest.substring(end);
		if (address.contains('[') || address.contains(']')) {
			return invalid();
		}
	}

	auto const service = rest.substring(1).trim();
	if (service.contains(':')) {
		return invalid();
	}

	return Ok(DialString{*protocol, address, service});
}
