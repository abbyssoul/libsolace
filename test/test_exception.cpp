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

#include <cerrno>
#include <cstring>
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

TEST(TestException, whatAndGetMessage) {
	auto const ex = Exception{"base error"};
	EXPECT_EQ(StringView{"base error"}, ex.getMessage());
	EXPECT_EQ(StringView{"base error"}, ex.toString());
	EXPECT_STREQ("base error", ex.what());
}

TEST(TestException, illegalArgumentException) {
	auto const defaultEx = IllegalArgumentException{};
	EXPECT_EQ(StringView{"IllegalArgumentException"}, defaultEx.toString());
	EXPECT_STREQ("IllegalArgumentException", defaultEx.what());

	auto const namedEx = IllegalArgumentException{"offset"};
	EXPECT_EQ(StringView{"Illegal argument 'offset'"}, namedEx.toString());
}

TEST(TestException, indexOutOfRangeException) {
	EXPECT_EQ(StringView{"Index out of range"}, IndexOutOfRangeException{}.toString());

	auto const u16Ex = IndexOutOfRangeException{uint16{10}, uint16{0}, uint16{5}};
	EXPECT_EQ(StringView{"Index out of range: 10 is out of range [0, 5)"}, u16Ex.toString());

	auto const u32Ex = IndexOutOfRangeException{uint32{20}, uint32{1}, uint32{10}};
	EXPECT_EQ(StringView{"Index out of range: 20 is out of range [1, 10)"}, u32Ex.toString());

	auto const u64Ex = IndexOutOfRangeException{uint64{30}, uint64{2}, uint64{15}};
	EXPECT_EQ(StringView{"Index out of range: 30 is out of range [2, 15)"}, u64Ex.toString());

	auto const u16Prefixed = IndexOutOfRangeException{uint16{7}, uint16{0}, uint16{4}, "row"};
	EXPECT_EQ(StringView{"row: 7 is out of range [0, 4)"}, u16Prefixed.toString());

	auto const u32Prefixed = IndexOutOfRangeException{uint32{8}, uint32{0}, uint32{4}, "col"};
	EXPECT_EQ(StringView{"col: 8 is out of range [0, 4)"}, u32Prefixed.toString());

	auto const u64Prefixed = IndexOutOfRangeException{uint64{9}, uint64{0}, uint64{4}, "pos"};
	EXPECT_EQ(StringView{"pos: 9 is out of range [0, 4)"}, u64Prefixed.toString());
}

TEST(TestException, overflowException) {
	auto const named16 = OverflowException{"len", uint16{20}, uint16{0}, uint16{16}};
	EXPECT_EQ(StringView{"Value 'len'=20 overflows range [0, 16)"}, named16.toString());

	auto const named32 = OverflowException{"size", uint32{100}, uint32{0}, uint32{64}};
	EXPECT_EQ(StringView{"Value 'size'=100 overflows range [0, 64)"}, named32.toString());

	auto const named64 = OverflowException{"cap", uint64{1024}, uint64{0}, uint64{512}};
	EXPECT_EQ(StringView{"Value 'cap'=1024 overflows range [0, 512)"}, named64.toString());

	auto const anon16 = OverflowException{uint16{5}, uint16{0}, uint16{4}};
	EXPECT_EQ(StringView{"Value: 5 overflows range [0, 4)"}, anon16.toString());

	auto const anon32 = OverflowException{uint32{6}, uint32{0}, uint32{4}};
	EXPECT_EQ(StringView{"Value: 6 overflows range [0, 4)"}, anon32.toString());

	auto const anon64 = OverflowException{uint64{7}, uint64{0}, uint64{4}};
	EXPECT_EQ(StringView{"Value: 7 overflows range [0, 4)"}, anon64.toString());
}

TEST(TestException, noSuchElementAndInvalidStateAndIOExceptions) {
	EXPECT_EQ(StringView{"No such element"}, NoSuchElementException{}.toString());
	EXPECT_EQ(StringView{"No such element key"}, NoSuchElementException{"key"}.toString());

	EXPECT_EQ(StringView{"Invalid State"}, InvalidStateException{}.toString());
	EXPECT_EQ(StringView{"Invalid State empty"}, InvalidStateException{"empty"}.toString());

	auto const ioMsgOnly = IOException{StringView{"broken pipe"}};
	EXPECT_EQ(-1, ioMsgOnly.getErrorCode());
	EXPECT_EQ(StringView{"broken pipe"}, ioMsgOnly.toString());

	auto const ioErrnoOnly = IOException{ENOENT};
	EXPECT_EQ(ENOENT, ioErrnoOnly.getErrorCode());
	EXPECT_TRUE(ioErrnoOnly.toString().startsWith("IOException["));
	EXPECT_TRUE(ioErrnoOnly.toString().contains(std::strerror(ENOENT)));

	auto const notOpen = NotOpen{};
	EXPECT_EQ(-1, notOpen.getErrorCode());
	EXPECT_EQ(StringView{"File descriptor not opened"}, notOpen.toString());
}

TEST(TestException, stringWriterIntegerFormattingAndTruncation) {
	using details::StringWriter;

	EXPECT_EQ(3U, StringWriter::measure(uint16{123}));
	EXPECT_EQ(5U, StringWriter::measure(uint32{65536}));
	EXPECT_EQ(10U, StringWriter::measure(uint64{1000000000ULL}));
	EXPECT_EQ(4U, StringWriter::measure(int16{-321}));
	EXPECT_EQ(6U, StringWriter::measure(int32{-12345}));
	EXPECT_EQ(11U, StringWriter::measure(int64{-1000000000LL}));

	auto const formatted = StringWriter{64}
			.appendFormatted(uint16{12})
			.append(",")
			.appendFormatted(uint32{345})
			.append(",")
			.appendFormatted(uint64{6789})
			.append(",")
			.appendFormatted(int16{-1})
			.append(",")
			.appendFormatted(int32{-23})
			.append(",")
			.appendFormatted(int64{-456})
			.build();
	EXPECT_EQ(StringView{"12,345,6789,-1,-23,-456"}, formatted.view());

	// Truncation when remaining capacity is smaller than formatted output, and zero-capacity writes
	auto const truncated = StringWriter{3}
			.appendFormatted(int32{12345})
			.append("ignored")
			.build();
	EXPECT_EQ(StringView{"12"}, truncated.view());

	auto const emptyWriter = StringWriter{0}
			.appendFormatted(int32{99})
			.build();
	EXPECT_EQ(0U, emptyWriter.size());
}
