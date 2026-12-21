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
 * libSolace Unit Test Suit
 *	@file test/test_exception.cpp
 *	@brief		Test suit for Solace::Exception hierarchy
 ******************************************************************************/
#include <solace/exception.hpp>    // Class being tested.

#include <gtest/gtest.h>

#include <type_traits>

using namespace Solace;

// A thrown object must be copy-constructible (MSVC C5272 otherwise).
static_assert(std::is_nothrow_copy_constructible_v<Exception>);
static_assert(std::is_nothrow_copy_constructible_v<IllegalArgumentException>);
static_assert(std::is_nothrow_copy_constructible_v<IndexOutOfRangeException>);
static_assert(std::is_nothrow_copy_constructible_v<OverflowException>);
static_assert(std::is_nothrow_copy_constructible_v<NoSuchElementException>);
static_assert(std::is_nothrow_copy_constructible_v<InvalidStateException>);
static_assert(std::is_nothrow_copy_constructible_v<IOException>);
static_assert(std::is_nothrow_copy_constructible_v<NotOpen>);


TEST(TestException, copyKeepsMessage) {
	auto const original = Exception{"something went wrong"};
	auto const copy = original;

	EXPECT_EQ(original.toString(), copy.toString());
	EXPECT_NE(original.toString().data(), copy.toString().data());
}

TEST(TestException, copyOfDerivedKeepsState) {
	auto const original = IOException{42, StringView{"disk on fire"}};
	auto const copy = original;

	EXPECT_EQ(42, copy.getErrorCode());
	EXPECT_EQ(original.toString(), copy.toString());
}

TEST(TestException, moveAssignReleasesPreviousMessage) {
	auto target = details::ErrorString{StringView{"first"}};
	target = details::ErrorString{StringView{"second"}};

	EXPECT_EQ(StringView{"second"}, target.view());
}

TEST(TestException, copyAssignIsDeep) {
	auto const source = details::ErrorString{StringView{"source"}};
	auto target = details::ErrorString{StringView{"target"}};
	target = source;

	EXPECT_EQ(source.view(), target.view());
	EXPECT_NE(source.view().data(), target.view().data());
}

TEST(TestException, caughtExceptionCanBeCopied) {
	try {
		raise<InvalidStateException>("tag");
		FAIL() << "raise must throw";
	} catch (InvalidStateException const& e) {
		auto const copy = e;
		EXPECT_EQ(e.toString(), copy.toString());
	}
}
