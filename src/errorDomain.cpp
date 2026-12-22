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
 *	@file		errorDomain.cpp
 *	@brief		Implementation of the Error Domain
 ******************************************************************************/
#include "solace/errorDomain.hpp"


using namespace Solace;

namespace {

struct Registry {
	struct Entry {
		AtomValue	 category;
		ErrorDomain* domain;
	};

	static constexpr uint32 Capacity = 128;
	Entry					entries[Capacity]{};
	uint32					count{};
};

Registry&
registry() noexcept {
	// Other translation units register their domains during static initialization.
	static Registry instance{};
	return instance;
}

}  // namespace


uint32
Solace::registerErrorDomain(AtomValue categoryId, ErrorDomain& domain) noexcept {
	auto& map = registry();
	for (uint32 i = 0; i < map.count; ++i) {
		auto const& entry = map.entries[i];
		if (entry.category == categoryId) {
			return entry.domain == &domain ? i + 1 : 0;
		}
	}

	if (map.count == Registry::Capacity) {
		return 0;
	}
	map.entries[map.count] = {categoryId, &domain};
	return ++map.count;
}


Optional<ErrorDomain&>
Solace::findErrorDomain(AtomValue categoryId) noexcept {
	auto const& map = registry();
	for (uint32 i = 0; i < map.count; ++i) {
		auto const& entry = map.entries[i];
		if (entry.category == categoryId) {
			return Optional<ErrorDomain&>{std::ref(*entry.domain)};
		}
	}

	return none;
}
