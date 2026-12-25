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
 * @file: test/test_stringBuilder.cpp
*******************************************************************************/
#include <solace/stringBuilder.hpp>	 // Class being tested
#include <solace/memoryManager.hpp>
#include <solace/exception.hpp>

#include <gtest/gtest.h>
#include "typeDesign.hpp"
#include <cstring>

using namespace Solace;

static_assert(IsMoveOnly<StringBuilder>, "StringBuilder owns its buffer");

class TestStringBuilder: public ::testing::Test  {

public:
    static const char* someConstString;
    MemoryManager _memoryManager;

    StringBuilder moveMe() {
		return { _memoryManager.allocate(strlen(someConstString)).unwrap(), someConstString };
	}

public:

    TestStringBuilder(): _memoryManager(4096)
    {
    }

};


TEST_F(TestStringBuilder, testNullString) {
	auto mem = _memoryManager.allocate(5);
	ASSERT_TRUE(mem.isOk());
	EXPECT_NO_THROW(StringBuilder(mem.moveResult(), nullptr));
}

/**
    * Test construction calls
    */
TEST_F(TestStringBuilder, testConstruction) {
    const StringView constStr { someConstString };

    {   // empty buffer usage
		auto mem = _memoryManager.allocate(0);
		ASSERT_TRUE(mem.isOk());
		StringBuilder const empty{mem.moveResult()};

        EXPECT_TRUE(empty.empty());
        EXPECT_TRUE(empty.toString().empty());
    }

    {   // Empty string post-conditions
		auto mem = _memoryManager.allocate(2 * constStr.size());
		ASSERT_TRUE(mem.isOk());
		StringBuilder const empty{mem.moveResult()};  // No throw?

        EXPECT_TRUE(empty.empty());
        EXPECT_TRUE(empty.toString().empty());
    }

    {
		auto mem = _memoryManager.allocate(strlen(someConstString));
		ASSERT_TRUE(mem.isOk());

		StringBuilder const sb{mem.moveResult(), someConstString};

        EXPECT_TRUE(!sb.empty());
        EXPECT_EQ(constStr, sb.view());
    }

    {
		auto mem = _memoryManager.allocate(2 * constStr.size());
		ASSERT_TRUE(mem.isOk());
		StringBuilder const sb{mem.moveResult(), constStr};

        EXPECT_TRUE(!sb.empty());
        EXPECT_EQ(constStr, sb.view());
    }

    {  // Test move construction
		StringBuilder const sb = moveMe();

        EXPECT_TRUE(!sb.empty());
        EXPECT_EQ(constStr, sb.view());
    }
}

/**
    * Test toString conversion
    */
TEST_F(TestStringBuilder, testToString) {
	auto mem = _memoryManager.allocate(strlen(someConstString));
	ASSERT_TRUE(mem.isOk());

	StringBuilder const ident{mem.moveResult(), someConstString};

    auto const str = ident.toString();

    EXPECT_EQ(str, ident.toString());
    EXPECT_EQ(StringView(someConstString), str);
}

TEST_F(TestStringBuilder, testMeasureFormatted) {
	EXPECT_EQ(1U, StringBuilder::measure('x'));
	EXPECT_EQ(5U, StringBuilder::measure(StringView{"hello"}));
	EXPECT_EQ(6U, StringBuilder::measure("hello"));

	EXPECT_EQ(5U, StringBuilder::measureFormatted(uint16{65535}));
	EXPECT_EQ(10U, StringBuilder::measureFormatted(uint32{4294967295U}));
	EXPECT_EQ(11U, StringBuilder::measureFormatted(uint64{12345678901ULL}));
	EXPECT_EQ(6U, StringBuilder::measureFormatted(int16{-32768}));
	EXPECT_EQ(7U, StringBuilder::measureFormatted(int32{-123456}));
	EXPECT_EQ(12U, StringBuilder::measureFormatted(int64{-12345678901LL}));
}

TEST_F(TestStringBuilder, testMutableMemoryViewConstructionAndSwap) {
	byte rawA[32] = {0};
	byte rawB[32] = {0};

	StringBuilder sbA{wrapMemory(rawA), StringView{"alpha"}};
	StringBuilder sbB{wrapMemory(rawB), StringView{"beta"}};

	EXPECT_EQ(5U, sbA.length());
	EXPECT_EQ(27U, sbA.remaining());
	EXPECT_EQ(StringView{"alpha"}, sbA.view());

	swap(sbA, sbB);
	EXPECT_EQ(StringView{"beta"}, sbA.view());
	EXPECT_EQ(StringView{"alpha"}, sbB.view());

	sbA = mv(sbB);
	EXPECT_EQ(StringView{"alpha"}, sbA.view());
}

TEST_F(TestStringBuilder, testAppendVariantsAndBuild) {
	auto maybeMem = _memoryManager.allocate(64);
	ASSERT_TRUE(maybeMem.isOk());

	auto maybePiece = makeString("!");
	ASSERT_TRUE(maybePiece.isOk());

	StringBuilder sb{maybeMem.moveResult()};
	sb.append('A')
			.append(Char{StringView{"€"}.view()})
			.append(StringView{":"})
			.append(uint16{12})
			.append(',')
			.append(uint32{345})
			.append(',')
			.append(uint64{67890})
			.appendFormat(StringView{"-"})
			.append(maybePiece.unwrap());

	EXPECT_EQ(StringView{"A€:12,345,67890-!"}, sb.view());

	auto const built = sb.build();
	EXPECT_EQ(StringView{"A€:12,345,67890-!"}, built.view());
}

TEST_F(TestStringBuilder, testAppendOverflowDoesNotAdvance) {
	byte raw[4] = {0};
	StringBuilder sb{wrapMemory(raw)};
	sb.append(uint32{12345});  // Needs 6 bytes with NUL; must not advance
	EXPECT_TRUE(sb.empty());
	EXPECT_EQ(0U, sb.length());
}

TEST_F(TestStringBuilder, testSubstringAndIndexOf) {
	byte raw[32] = {0};
	StringBuilder sb{wrapMemory(raw), StringView{"ab€cd"}};

	EXPECT_EQ(StringView{"ab"}, sb.substring(0, 2));
	EXPECT_EQ(StringView{"cd"}, sb.substring(5, 7));

	auto const idxFirst = sb.indexOf(Char{'a'});
	ASSERT_TRUE(idxFirst.isSome());
	EXPECT_EQ(0U, idxFirst.get());

	auto const idxEuro = sb.indexOf(Char{StringView{"€"}.view()});
	ASSERT_TRUE(idxEuro.isSome());
	EXPECT_EQ(2U, idxEuro.get());

	auto const idxLast = sb.indexOf(Char{'d'});
	ASSERT_TRUE(idxLast.isSome());
	EXPECT_EQ(6U, idxLast.get());

	EXPECT_TRUE(sb.indexOf(Char{'a'}, 1).isNone());
	EXPECT_TRUE(sb.indexOf(Char{'z'}).isNone());
	EXPECT_TRUE(sb.indexOf(Char{'a'}, sb.length()).isNone());

	// Invalid UTF-8 continuation byte has 0 byte-length
	byte const invalidUtf8[] = {0x80};
	EXPECT_TRUE(sb.indexOf(Char{wrapMemory(invalidUtf8)}).isNone());
}

const char* TestStringBuilder::someConstString = "Some static string";
