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
 * libSolace Unit Test Suit
 *	@file test/test_variableSpan.cpp
 *	@brief		Test set of Solace::VariableSpan
 ******************************************************************************/
#include <solace/variableSpan.hpp>    // Class being tested.

#include <solace/stringView.hpp>
#include <solace/byteWriter.hpp>

#include <gtest/gtest.h>
#include "mockTypes.hpp"

using namespace Solace;


TEST(VariableSpan, dafaultConstructedSpanEmpty) {
	VariableSpan<StringView> v{};

	ASSERT_EQ(v.size(), 0);
	ASSERT_EQ(v.empty(), true);
	ASSERT_EQ(v.begin(), v.end());
}


TEST(VariableSpan, emptySpan) {

	byte buffer[1];
	auto data = wrapMemory(buffer);

	VariableSpan<StringView> v{0, data};

	ASSERT_EQ(v.size(), 0);
	ASSERT_EQ(v.empty(), true);
	ASSERT_EQ(v.begin(), v.end());
}


TEST(VariableSpan, singleElementSpan) {

	byte buffer[32];
	auto data = wrapMemory(buffer);
	StringLiteral message{"hello"};
	ByteWriter writer{data};
	writer.write(message.size());
	writer.write(message.view());

	VariableSpan<StringView> v{1, data};

	ASSERT_EQ(v.size(), 1);
	ASSERT_EQ(v.empty(), false);

	auto it = v.begin();
	ASSERT_EQ(*it, message);
}


TEST(VariableSpan, varElementSpan) {

	byte buffer[128];
	auto data = wrapMemory(buffer);

	ByteWriter writer{data};
	StringLiteral messages[] = {{"one"}, {"world"}, {"hello"}};
	for (auto message : messages) {
		writer.write(message.size());
		writer.write(message.view());
	}

	VariableSpan<StringView> v{3, data};

	ASSERT_EQ(v.size(), 3);
	ASSERT_EQ(v.empty(), false);

	uint16 index = 0;
	for (auto i : v) {
		ASSERT_EQ(i, messages[index]);
		index++;
	}
}

TEST(VariableSpan, invalidSequencesLeaveTheCursorUntouched) {
	byte data[] = {9, 1, 0, 'a', 2, 0, 'b'};
	auto reader = ByteReader{wrapMemory(data)};
	ASSERT_TRUE(reader.position(1));
	EXPECT_FALSE((makeVariableSpan<StringView, uint16, EncoderType::LittleEndian>(reader, 2)));
	EXPECT_EQ(1U, reader.position());
	ASSERT_TRUE(reader.limit(2));
	EXPECT_FALSE(makeVariableSpan<StringView>(reader, 1));
	EXPECT_FALSE(makeVariableSpan<StringView>(reader, 65536));
	EXPECT_TRUE(makeVariableSpan<StringView>(reader, 0));
	EXPECT_EQ(1U, reader.position());
	auto invalid = VariableSpan<StringView>{1, reader.viewRemaining()};
	EXPECT_ANY_THROW((void)*invalid.begin());
}

TEST(VariableSpan, checkedSpanConsumesOnlyItsOwnFields) {
	byte data[] = {0, 0, 0, 2, 'o', 'k', 1, 0, '!', 42};
	auto reader = ByteReader{wrapMemory(data)};
	auto big	= makeVariableSpan<StringView, uint16, EncoderType::BigEndian>(reader, 2);
	ASSERT_TRUE(big);
	auto it = big.unwrap().begin();
	EXPECT_TRUE((*it).empty());
	EXPECT_EQ("ok", *++it);
	EXPECT_EQ(6U, reader.position());
	auto little = makeVariableSpan<StringView, uint16, EncoderType::LittleEndian>(reader, 1);
	ASSERT_TRUE(little);
	EXPECT_EQ("!", *little.unwrap().begin());
	EXPECT_EQ(42, reader.get().unwrap());
}

TEST(VariableSpan, rejectsUnrepresentableStringLength) {
	byte data[65536 + sizeof(uint32)]{};
	auto writer = ByteWriter{wrapMemory(data)};
	ASSERT_TRUE(writer.write(uint32{65536}));
	auto reader = ByteReader{wrapMemory(data)};
	EXPECT_FALSE((makeVariableSpan<StringView, uint32>(reader, 1)));
	EXPECT_EQ(0U, reader.position());
	EXPECT_TRUE((makeVariableSpan<MemoryView, uint32>(reader, 1)));
}
