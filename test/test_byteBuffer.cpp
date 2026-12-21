/*
*  Copyright 2022 Ivan Ryabov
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
 * @file: test/test_byteBuffer.cpp
 ********************************************************************************/
#include <solace/byteBuffer.hpp>  // Class being tested

#include <gtest/gtest.h>

#include <type_traits>


using namespace Solace;


static_assert(std::is_nothrow_default_constructible_v<ByteBuffer<8>>);
static_assert(std::is_nothrow_copy_constructible_v<ByteBuffer<8>>);
static_assert(std::is_nothrow_move_constructible_v<ByteBuffer<8>>);
static_assert(std::is_nothrow_move_assignable_v<ByteBuffer<8>>);
static_assert(!std::is_convertible_v<MemoryView, ByteBuffer<8>>, "Construction from a view must be explicit");
static_assert(std::is_nothrow_constructible_v<ByteBuffer<8>, std::initializer_list<byte>>);
static_assert(ByteBuffer<8>::capacity() == 8);


TEST(TestByteBuffer, copyMinBytes) {
	byte dest[10] = {0};
	byte const src[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

	auto destMem = wrapMemory(dest);
	auto const srcMem = wrapMemory(src);

	EXPECT_EQ(0U, copyMinBytes(MutableMemoryView{}, MemoryView{}));
	EXPECT_EQ(0U, copyMinBytes(MutableMemoryView{}, srcMem));
	EXPECT_EQ(0U, copyMinBytes(destMem, MemoryView{}));

	EXPECT_EQ(3U, copyMinBytes(destMem.slice(0, 3), srcMem));
	EXPECT_EQ(1, dest[0]);
	EXPECT_EQ(3, dest[2]);
	EXPECT_EQ(0, dest[3]);

	EXPECT_EQ(3U, copyMinBytes(destMem, srcMem.slice(5, 8)));
	EXPECT_EQ(6, dest[0]);
	EXPECT_EQ(8, dest[2]);

	EXPECT_EQ(10U, copyMinBytes(destMem, srcMem));
	EXPECT_EQ(srcMem, destMem);
}

TEST(TestByteBuffer, copyMinBytesOverlapping) {
	byte mem[] = {1, 2, 3, 4, 5};
	auto view = wrapMemory(mem);

	EXPECT_EQ(4U, copyMinBytes(view.slice(1, 5), view.slice(0, 4)));
	EXPECT_EQ(1, mem[0]);
	EXPECT_EQ(1, mem[1]);
	EXPECT_EQ(2, mem[2]);
	EXPECT_EQ(3, mem[3]);
	EXPECT_EQ(4, mem[4]);
}

TEST(TestByteBuffer, defaultConstructedIsEmpty) {
	auto const buffer = ByteBuffer<16>{};

	EXPECT_TRUE(buffer.empty());
	EXPECT_EQ(0U, buffer.size());
	EXPECT_EQ(16U, buffer.capacity());
	EXPECT_TRUE(buffer.data().empty());
	EXPECT_EQ(16U, buffer.storage().size());
	for (ByteBuffer<16>::size_type i = 0; i < buffer.capacity(); ++i) {
		EXPECT_EQ(0, buffer[i]);
	}
}

TEST(TestByteBuffer, constructFromView) {
	byte const src[] = {7, 8, 9};

	auto const buffer = ByteBuffer<8>{wrapMemory(src)};
	EXPECT_FALSE(buffer.empty());
	EXPECT_EQ(3U, buffer.size());
	EXPECT_EQ(wrapMemory(src), buffer.data());
}

TEST(TestByteBuffer, constructFromViewTruncatesToCapacity) {
	byte const src[] = {1, 2, 3, 4, 5, 6};

	auto const buffer = ByteBuffer<4>{wrapMemory(src)};
	EXPECT_EQ(4U, buffer.size());
	EXPECT_EQ(wrapMemory(src).slice(0, 4), buffer.data());
}

TEST(TestByteBuffer, constructFromInitializerList) {
	auto const buffer = ByteBuffer<4>{0xDE, 0xAD, 0xBE};
	EXPECT_EQ(3U, buffer.size());
	EXPECT_EQ(0xDE, buffer[0]);
	EXPECT_EQ(0xAD, buffer[1]);
	EXPECT_EQ(0xBE, buffer[2]);

	ByteBuffer<4> const copyInitialized = {1, 2};
	EXPECT_EQ(2U, copyInitialized.size());
	EXPECT_EQ(2, copyInitialized[1]);

	// Empty braces still select the default constructor
	EXPECT_TRUE((ByteBuffer<4>{}).empty());
}

TEST(TestByteBuffer, constructFromInitializerListTruncatesToCapacity) {
	auto const buffer = ByteBuffer<2>{1, 2, 3, 4};
	EXPECT_EQ(2U, buffer.size());
	EXPECT_EQ(1, buffer[0]);
	EXPECT_EQ(2, buffer[1]);
}

TEST(TestByteBuffer, writeReplacesContent) {
	auto buffer = ByteBuffer<8>{};

	EXPECT_EQ(5U, buffer.write({1, 2, 3, 4, 5}));
	EXPECT_EQ(5U, buffer.size());

	EXPECT_EQ(2U, buffer.write({9, 8}));
	EXPECT_EQ(2U, buffer.size());
	EXPECT_EQ(9, buffer[0]);
	EXPECT_EQ(8, buffer[1]);

	EXPECT_EQ(0U, buffer.write(MemoryView{}));
	EXPECT_TRUE(buffer.empty());
}

TEST(TestByteBuffer, writeTruncatesToCapacity) {
	auto buffer = ByteBuffer<3>{};

	EXPECT_EQ(3U, buffer.write({1, 2, 3, 4, 5}));
	EXPECT_EQ(3U, buffer.size());
	EXPECT_EQ(3, buffer[2]);
}

TEST(TestByteBuffer, assignInitializerList) {
	auto buffer = ByteBuffer<4>{};
	buffer = {0xAB, 0xCD};

	EXPECT_EQ(2U, buffer.size());
	EXPECT_EQ(0xAB, buffer[0]);
	EXPECT_EQ(0xCD, buffer[1]);
}

TEST(TestByteBuffer, dataIsSliceOfStorage) {
	auto buffer = ByteBuffer<8>{};
	buffer.write({1, 2, 3});

	auto const data = buffer.data();
	EXPECT_EQ(3U, data.size());
	EXPECT_EQ(buffer.storage().dataAddress(), data.dataAddress());
	EXPECT_EQ(8U, buffer.storage().size());
}

TEST(TestByteBuffer, writeThroughStorageAndResetSize) {
	auto buffer = ByteBuffer<4>{};
	auto storage = buffer.storage();
	storage[0] = 42;
	storage[1] = 43;
	EXPECT_TRUE(buffer.empty());

	EXPECT_EQ(2U, buffer.resetSize(2));
	EXPECT_EQ(2U, buffer.size());
	EXPECT_EQ(42, buffer.data()[0]);
	EXPECT_EQ(43, buffer.data()[1]);

	EXPECT_EQ(4U, buffer.resetSize(100));
	EXPECT_EQ(4U, buffer.size());

	EXPECT_EQ(0U, buffer.resetSize(0));
	EXPECT_TRUE(buffer.empty());
}

TEST(TestByteBuffer, copyIsIndependent) {
	auto original = ByteBuffer<4>{};
	original.write({1, 2, 3});

	auto copy = original;
	EXPECT_EQ(original.data(), copy.data());
	EXPECT_NE(original.storage().dataAddress(), copy.storage().dataAddress());

	copy.write({5});
	EXPECT_EQ(3U, original.size());
	EXPECT_EQ(1, original[0]);
	EXPECT_EQ(1U, copy.size());
	EXPECT_EQ(5, copy[0]);
}

TEST(TestByteBuffer, moveKeepsContent) {
	auto source = ByteBuffer<4>{};
	source.write({1, 2, 3});

	auto moved = mv(source);
	EXPECT_EQ(3U, moved.size());
	EXPECT_EQ(1, moved[0]);
	EXPECT_EQ(3, moved[2]);

	auto assigned = ByteBuffer<4>{};
	assigned = mv(moved);
	EXPECT_EQ(3U, assigned.size());
	EXPECT_EQ(2, assigned[1]);
}

TEST(TestByteBuffer, swap) {
	auto a = ByteBuffer<4>{};
	a.write({1, 2, 3});
	auto b = ByteBuffer<4>{};
	b.write({9});

	swap(a, b);
	EXPECT_EQ(1U, a.size());
	EXPECT_EQ(9, a[0]);
	EXPECT_EQ(3U, b.size());
	EXPECT_EQ(1, b[0]);
	EXPECT_EQ(3, b[2]);
}
