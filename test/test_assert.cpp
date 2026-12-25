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
 *	@file		test/test_assert.cpp
 *	@brief		Test suite for Solace assertion helpers
 ******************************************************************************/
#include <solace/assert.hpp>    // Class being tested.
#include <solace/exception.hpp>

#include <gtest/gtest.h>

#include <cerrno>

using namespace Solace;


TEST(TestAssert, assertTrueAndFail) {
	EXPECT_NO_THROW(assertTrue(true));
	EXPECT_NO_THROW(assertTrue(true, "ok"));

	EXPECT_THROW(assertTrue(false), Exception);
	EXPECT_THROW(assertTrue(false, "boom"), Exception);
	EXPECT_THROW(assertFail("explicit"), Exception);
}

TEST(TestAssert, assertErrnoAndFailErrno) {
	EXPECT_NO_THROW(assertErrno(true, "ok"));

	errno = EACCES;
	try {
		assertErrno(false, "read");
		FAIL() << "assertErrno(false) must throw";
	} catch (IOException const& e) {
		EXPECT_EQ(EACCES, e.getErrorCode());
		EXPECT_TRUE(e.toString().startsWith("read["));
	}

	errno = EINVAL;
	try {
		assertFailErrno("ioctl");
		FAIL() << "assertFailErrno must throw";
	} catch (IOException const& e) {
		EXPECT_EQ(EINVAL, e.getErrorCode());
		EXPECT_TRUE(e.toString().startsWith("ioctl["));
	}
}

TEST(TestAssert, assertNullAndNotNull) {
	int value = 42;
	int* nonNull = &value;
	int* nullPtr = nullptr;

	EXPECT_EQ(nullptr, assertNull(nullPtr));
	EXPECT_EQ(nullptr, assertNull(static_cast<void const*>(nullptr), "expected null"));
	EXPECT_THROW(assertNull(nonNull), Exception);
	EXPECT_THROW(assertNull(static_cast<void const*>(nonNull), "not null"), Exception);

	EXPECT_EQ(nonNull, assertNotNull(nonNull));
	EXPECT_EQ(static_cast<void const*>(nonNull), assertNotNull(static_cast<void const*>(nonNull), "valid"));
	EXPECT_THROW(assertNotNull(nullPtr), Exception);
	EXPECT_THROW(assertNotNull(static_cast<void const*>(nullptr), "null"), Exception);
}

TEST(TestAssert, assertValueInRangeUint16) {
	EXPECT_EQ(uint16{5}, assertValueInRange(uint16{5}, uint16{2}, uint16{10}));
	EXPECT_EQ(uint16{2}, assertValueInRange(uint16{2}, uint16{2}, uint16{10}));
	EXPECT_THROW(assertValueInRange(uint16{1}, uint16{2}, uint16{10}), IndexOutOfRangeException);
	EXPECT_THROW(assertValueInRange(uint16{10}, uint16{2}, uint16{10}), IndexOutOfRangeException);

	EXPECT_EQ(uint16{5}, assertValueInRange(uint16{5}, uint16{2}, uint16{10}, "u16"));
	EXPECT_THROW(assertValueInRange(uint16{1}, uint16{2}, uint16{10}, "u16"), IndexOutOfRangeException);
	EXPECT_THROW(assertValueInRange(uint16{10}, uint16{2}, uint16{10}, "u16"), IndexOutOfRangeException);
}

TEST(TestAssert, assertValueInRangeUint32) {
	EXPECT_EQ(uint32{5}, assertValueInRange(uint32{5}, uint32{2}, uint32{10}));
	EXPECT_EQ(uint32{2}, assertValueInRange(uint32{2}, uint32{2}, uint32{10}));
	EXPECT_THROW(assertValueInRange(uint32{1}, uint32{2}, uint32{10}), IndexOutOfRangeException);
	EXPECT_THROW(assertValueInRange(uint32{10}, uint32{2}, uint32{10}), IndexOutOfRangeException);

	EXPECT_EQ(uint32{5}, assertValueInRange(uint32{5}, uint32{2}, uint32{10}, "u32"));
	EXPECT_THROW(assertValueInRange(uint32{1}, uint32{2}, uint32{10}, "u32"), IndexOutOfRangeException);
	EXPECT_THROW(assertValueInRange(uint32{10}, uint32{2}, uint32{10}, "u32"), IndexOutOfRangeException);
}

TEST(TestAssert, assertValueInRangeUint64) {
	EXPECT_EQ(uint64{5}, assertValueInRange(uint64{5}, uint64{2}, uint64{10}));
	EXPECT_EQ(uint64{2}, assertValueInRange(uint64{2}, uint64{2}, uint64{10}));
	EXPECT_THROW(assertValueInRange(uint64{1}, uint64{2}, uint64{10}), IndexOutOfRangeException);
	EXPECT_THROW(assertValueInRange(uint64{10}, uint64{2}, uint64{10}), IndexOutOfRangeException);

	EXPECT_EQ(uint64{5}, assertValueInRange(uint64{5}, uint64{2}, uint64{10}, "u64"));
	EXPECT_THROW(assertValueInRange(uint64{1}, uint64{2}, uint64{10}, "u64"), IndexOutOfRangeException);
	EXPECT_THROW(assertValueInRange(uint64{10}, uint64{2}, uint64{10}, "u64"), IndexOutOfRangeException);
}

TEST(TestAssert, assertIndexInRange) {
	EXPECT_EQ(uint16{0}, assertIndexInRange(uint16{0}, uint16{4}, "i16"));
	EXPECT_THROW(assertIndexInRange(uint16{4}, uint16{4}, "i16"), IndexOutOfRangeException);

	EXPECT_EQ(uint32{3}, assertIndexInRange(uint32{3}, uint32{4}, "i32"));
	EXPECT_THROW(assertIndexInRange(uint32{4}, uint32{4}, "i32"), IndexOutOfRangeException);

	EXPECT_EQ(uint64{2}, assertIndexInRange(uint64{2}, uint64{4}, "i64"));
	EXPECT_THROW(assertIndexInRange(uint64{4}, uint64{4}, "i64"), IndexOutOfRangeException);
}

TEST(TestAssert, raiseInvalidStateError) {
	EXPECT_THROW(raiseInvalidStateError(), InvalidStateException);
	EXPECT_THROW(raiseInvalidStateError("bad state"), InvalidStateException);
}
