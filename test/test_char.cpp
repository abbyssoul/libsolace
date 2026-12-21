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
 * @file: test/test_char.cpp
*******************************************************************************/
#include <solace/char.hpp>  // Class being tested.

#include <solace/stringView.hpp>
#include <solace/output_utils.hpp>

#include <gtest/gtest.h>
#include "typeDesign.hpp"

using namespace Solace;

static_assert(IsNothrowCopyable<Char>);
static_assert(std::is_trivially_copyable_v<Char>, "Char is a plain code-point value");
static_assert(sizeof(Char) == sizeof(Char::value_type), "Char holds just one code point");


TEST(TestChar, testConstruction) {
	EXPECT_TRUE(Char::kMaxNbBytes >= sizeof(uint32));

	{
		Char const c;
		EXPECT_EQ(1U, c.bytes().size());
		EXPECT_EQ(0U, c.codePoint());
	}

	{
		Char const x{'c'};
		EXPECT_EQ(1U, x.bytes().size());
		EXPECT_EQ(static_cast<Char::value_type>('c'), x.codePoint());
	}

	{
		auto const c = Char{StringView{"💯"}.view()};
		EXPECT_EQ(static_cast<Char::value_type>(128175), c.codePoint());
	}

	{
		byte bytes[] = {0xE3, 0x81, 0xAA};
		auto const u = Char{wrapMemory(bytes)};

		EXPECT_EQ(static_cast<Char::value_type>(0x306a), u.codePoint());
		EXPECT_EQ(StringView{"な"}, StringView{u.bytes()});
	}
	{
		byte bytes[] = {0xE2, 0x9D, 0xA4};
		auto const u = Char{wrapMemory(bytes)};

		auto const runeBytes = u.bytes();
		EXPECT_EQ(static_cast<Char::size_type>(3), runeBytes.size());
		EXPECT_EQ(static_cast<byte>(0xE2), runeBytes[0]);
		EXPECT_EQ(static_cast<byte>(0x9D), runeBytes[1]);
		EXPECT_EQ(static_cast<byte>(0xA4), runeBytes[2]);
	}
}

TEST(TestChar, testAssignment) {
}

TEST(TestChar, testEquality) {
	Char const a{'a'};
	Char const b{'b'};
	EXPECT_TRUE(!a.equals(b));
}

TEST(TestChar, nulCodePointIsOneByte) {
	auto const c = Char{0U};
	EXPECT_EQ(1U, c.bytes().size());
	EXPECT_EQ(0, c.bytes()[0]);
	EXPECT_EQ(static_cast<Char::value_type>(0), c.codePoint());
}

TEST(TestChar, outOfRangeCodePointEncodesReplacementCharacter) {
	auto const c = Char{static_cast<Char::value_type>(0x110000)};
	EXPECT_EQ(3U, c.bytes().size());
	EXPECT_EQ(0xEF, c.bytes()[0]);
	EXPECT_EQ(0xBF, c.bytes()[1]);
	EXPECT_EQ(0xBD, c.bytes()[2]);
}

TEST(TestChar, unicodeUTF8) {
	{
		auto const c = Char{'$'};
		EXPECT_EQ(1U, c.bytes().size());
		EXPECT_EQ(static_cast<Char::value_type>(044), c.codePoint());
		EXPECT_EQ(0x24, c.bytes()[0]);
	}

	{
		auto const c = Char{StringView{"¢"}.view()};
		EXPECT_EQ(2U, c.bytes().size());
		EXPECT_EQ(static_cast<Char::value_type>(0242), c.codePoint());
		EXPECT_EQ(0xC2, c.bytes()[0]);
		EXPECT_EQ(0xA2, c.bytes()[1]);
	}

	{
		auto const c = Char{StringView{"ह"}.view()};
		EXPECT_EQ(3U, c.bytes().size());
		EXPECT_EQ(static_cast<Char::value_type>(004471), c.codePoint());
		EXPECT_EQ(0xE0, c.bytes()[0]);
		EXPECT_EQ(0xA4, c.bytes()[1]);
		EXPECT_EQ(0xB9, c.bytes()[2]);
	}

	{
		auto const c = Char{StringView{"€"}.view()};
		EXPECT_EQ(3U, c.bytes().size());
		EXPECT_EQ(static_cast<Char::value_type>(0x20ac), c.codePoint());
		EXPECT_EQ(0xe2, c.bytes()[0]);
		EXPECT_EQ(0x82, c.bytes()[1]);
		EXPECT_EQ(0xac, c.bytes()[2]);
	}
}
