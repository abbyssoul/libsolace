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
 *	@file		uuid.cpp
 ******************************************************************************/
#include "solace/uuid.hpp"
#include "solace/base16.hpp"
#include "solace/posixErrorDomain.hpp"

#include <random>
#include <cstring>  // memcmp (should review)


using namespace Solace;


UUID::UUID() noexcept
    : _bytes{0}
{
}

UUID::UUID(UUID&& rhs) noexcept {
    memcpy(_bytes, rhs._bytes, StaticSize);
}


UUID::UUID(UUID const& rhs) noexcept {
    memcpy(_bytes, rhs._bytes, StaticSize);
}


UUID::UUID(byte const bytes[StaticSize]) noexcept {
    memcpy(_bytes, bytes, StaticSize);
}


UUID& UUID::swap(UUID& rhs) noexcept {
    std::swap(_bytes, rhs._bytes);

    return (*this);
}


bool UUID::isNull() const noexcept {
    int summ = 0;
    for (auto v : _bytes) {
        summ += v;
    }

    return (summ == 0);
}

bool UUID::equals(UUID const& rhs) const noexcept {
    return memcmp(_bytes, rhs._bytes, size()) == 0;
}


UUID::reference
UUID::operator[] (size_type index) {
	index = assertIndexInRange(index, size(), "UUID[]");

    return _bytes[index];
}

UUID::value_type
UUID::operator[] (size_type index) const {
	index = assertIndexInRange(index, size(), "UUID[]");

    return _bytes[index];
}


bool Solace::operator < (UUID const& lhs, UUID const& rhs) noexcept {
    return memcmp(lhs._bytes, rhs._bytes, lhs.size()) < 0;
}


String
UUID::toString() const {
    char buffer[StringSize];

	auto result = makeString(toString(wrapMemory(buffer)));
	return (result)
		? result.moveResult()
		: String{};
}


StringView
UUID::toString(MutableMemoryView buffer) const {
	auto writer = ByteWriter{buffer};
	auto encoder = Base16Encoder{writer};

    auto dataView = view();
    // 123e4567-e89b-12d3-a456-426655440000
    // 8-4-4-4-12
	encoder.write(dataView.slice(0,   4));
	writer.write('-');
	encoder.write(dataView.slice(4,   6));
	writer.write('-');
	encoder.write(dataView.slice(6,   8));
	writer.write('-');
	encoder.write(dataView.slice(8,  10));
	writer.write('-');
	encoder.write(dataView.slice(10, 16));

	return StringView{buffer.slice(0, StringSize)};
}




Result<UUID, Error>
UUID::parse(StringView const& str) {
    if (str.size() != StringSize) {
		return makeError(SystemErrors::NODATA, "UUID::parse()");
    }

    // Canonical form: 8-4-4-4-12 hex digits, with dashes at offsets 8, 13, 18 and 23.
    byte data[StaticSize];
    size_type nbBytes = 0;
    auto const src = str.data();
    for (size_type i = 0; i < StringSize; ) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (src[i] != '-') {
                return makeError(BasicError::InvalidInput, "UUID::parse(): expected '-'");
            }

            i += 1;
            continue;
        }

        auto maybeByte = base16DecodeByte(src[i], src[i + 1]);
        if (!maybeByte) {
            return maybeByte.moveError();
        }

        data[nbBytes++] = *maybeByte;
        i += 2;
    }

    return Ok(makeUUID(wrapMemory(data)));
}


UUID
Solace::makeUUID(MemoryView view) {
    assertTrue(view.size() >= UUID::StaticSize);

    byte bytes[UUID::StaticSize];
    for (UUID::size_type i = 0; i < UUID::StaticSize; ++i) {
        bytes[i] = view[i];
    }

    return {bytes};
}


UUID
Solace::makeUUID(uint32 a0, uint32 a1, uint32 a2, uint32 a3) noexcept {
    byte data[UUID::StaticSize];
    ByteWriter writer{wrapMemory(data)};

    writer.write(a0);
    writer.write(a1);
    writer.write(a2);
    writer.write(a3);

    return {data};
}


UUID
Solace::makeRandomUUID() noexcept {
	std::random_device rd;
	std::default_random_engine randomGen{rd()};

	byte bytes[UUID::StaticSize];

	auto const step = sizeof(decltype(randomGen()));

	UUID::size_type i = 0;
	for (; i + step <= UUID::StaticSize; i += step) {
		auto const rndValue = randomGen();
		memcpy(bytes + i, &rndValue, step);
    }

	if (i < UUID::StaticSize) {
		auto const rndValue = randomGen();
		memcpy(bytes + i, &rndValue, UUID::StaticSize - i);
	}

    return {bytes};
}
