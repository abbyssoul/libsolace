/*
*  Copyright 2017 Ivan Ryabov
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
 * @file: test/test_writeBuffer.cpp
*******************************************************************************/
#include <solace/byteWriter.hpp>  // Class being tested

#include <gtest/gtest.h>
#include "typeDesign.hpp"

using namespace Solace;

static_assert(IsMoveOnly<ByteWriter>, "ByteWriter may own the resource it writes to");


TEST(TestByteWriter, fromByteBuffer) {
	constexpr ByteBufferBase::size_type kTestSize = 64;
	auto dataBuffer = ByteBuffer<kTestSize>{};

	auto buffer = ByteWriter{dataBuffer};
	EXPECT_EQ(kTestSize, buffer.capacity());
	EXPECT_EQ(kTestSize, buffer.limit());
	EXPECT_EQ(0U, buffer.position());
}

TEST(TestByteWriter, positioning) {
    byte mem[12];
    constexpr ByteWriter::size_type testSize = sizeof(mem);
	auto buffer = ByteWriter{wrapMemory(mem)};

    EXPECT_EQ(testSize, buffer.capacity());
    EXPECT_EQ(testSize, buffer.limit());
	EXPECT_EQ(0U, buffer.position());

    EXPECT_TRUE(buffer.position(buffer.position() + 12).isOk());
    EXPECT_TRUE(buffer.position(0).isOk());
    EXPECT_TRUE(buffer.advance(12).isOk());
    EXPECT_TRUE(buffer.position(0).isOk());

    for (ByteWriter::size_type i = 0; i < testSize; ++i) {
        buffer.advance(1);
    }
    EXPECT_EQ(buffer.limit(), buffer.position());

    EXPECT_TRUE(buffer.position(buffer.limit() + 1).isError());

    EXPECT_TRUE(buffer.position(buffer.limit()).isOk());
    EXPECT_TRUE(buffer.advance(1).isError());
}

TEST(TestByteWriter, write) {
    byte destMem[7];

    {  // Happy path
        byte bytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};

        auto writer = ByteWriter{wrapMemory(destMem)};
		EXPECT_TRUE(writer.write(wrapMemory(bytes)).isOk());
        EXPECT_EQ(writer.limit(), writer.position());
    }

    {  // Error cases
        byte const truckLoadOfData[] = {'a', 'b', 'c', 0, 'd', 'e', 'f', 'g'};
        auto viewBytes = wrapMemory(truckLoadOfData);

        auto writer = ByteWriter{wrapMemory(destMem)};
        // Attempt to write more bytes then fit into the dest buffer
        EXPECT_TRUE(writer.write(viewBytes).isError());
    }
}

TEST(TestByteWriter, writeByteBuffer) {
	constexpr ByteBufferBase::size_type kTestSize = 32;
	auto dest = ByteBuffer<kTestSize>{};

	auto buffer = ByteWriter{dest};
	EXPECT_EQ(kTestSize, buffer.capacity());
	EXPECT_EQ(kTestSize, buffer.limit());
	EXPECT_EQ(0U, buffer.position());

	auto src = ByteBuffer<kTestSize>{};
	ASSERT_EQ(4U, src.write({static_cast<byte>(0x84),
						   static_cast<byte>(0x2d),
						   static_cast<byte>(0xa3),
						   static_cast<byte>(0x80)}));
	EXPECT_TRUE(buffer.write(src).isOk());

	EXPECT_EQ(4U, dest.size());
	EXPECT_EQ(src.data(), dest.data());
	EXPECT_EQ(static_cast<byte>(0x84), dest[0]);
	EXPECT_EQ(static_cast<byte>(0x2d), dest[1]);
	EXPECT_EQ(static_cast<byte>(0xa3), dest[2]);
	EXPECT_EQ(static_cast<byte>(0x80), dest[3]);
}


TEST(TestByteWriter, writingIntoByteBufferUpdatesItsSize) {
	auto dest = ByteBuffer<8>{};
	auto writer = ByteWriter{dest};
	EXPECT_TRUE(dest.empty());

	EXPECT_TRUE(writer.write(uint8{1}).isOk());
	EXPECT_EQ(1U, dest.size());

	EXPECT_TRUE(writer.writeBE(uint16{0x0203}).isOk());
	EXPECT_EQ(3U, dest.size());
	EXPECT_EQ(1, dest[0]);
	EXPECT_EQ(2, dest[1]);
	EXPECT_EQ(3, dest[2]);

	// Failed write leaves the size unchanged
	byte const tooBig[6] = {};
	EXPECT_TRUE(writer.write(wrapMemory(tooBig)).isError());
	EXPECT_EQ(3U, dest.size());

	// Skipping ahead counts as written
	EXPECT_TRUE(writer.advance(2).isOk());
	EXPECT_EQ(5U, dest.size());
}


TEST(TestByteWriter, byteBufferSizeIsFurthestPositionWritten) {
	auto dest = ByteBuffer<8>{};
	auto writer = ByteWriter{dest};

	byte const data[] = {1, 2, 3, 4};
	EXPECT_TRUE(writer.write(wrapMemory(data)).isOk());
	EXPECT_EQ(4U, dest.size());

	// Overwriting the start does not shrink the data
	writer.rewind();
	EXPECT_TRUE(writer.write(uint8{9}).isOk());
	EXPECT_EQ(4U, dest.size());
	EXPECT_EQ(9, dest[0]);
	EXPECT_EQ(2, dest[1]);

	EXPECT_TRUE(writer.position(6).isOk());
	EXPECT_EQ(6U, dest.size());
}


TEST(TestByteWriter, writerOverByteBufferDiscardsPreviousContent) {
	auto dest = ByteBuffer<8>{};
	dest.write({1, 2, 3, 4, 5});
	ASSERT_EQ(5U, dest.size());

	auto writer = ByteWriter{dest};
	EXPECT_TRUE(dest.empty());

	EXPECT_TRUE(writer.write(uint8{7}).isOk());
	EXPECT_EQ(1U, dest.size());
	EXPECT_EQ(7, dest[0]);
}


TEST(TestByteWriter, movedWriterKeepsUpdatingByteBuffer) {
	auto dest = ByteBuffer<8>{};
	auto writer = ByteWriter{dest};
	EXPECT_TRUE(writer.write(uint8{1}).isOk());

	auto moved = mv(writer);
	EXPECT_TRUE(moved.write(uint8{2}).isOk());
	EXPECT_EQ(2U, dest.size());

	auto assigned = ByteWriter{};
	assigned = mv(moved);
	EXPECT_TRUE(assigned.write(uint8{3}).isOk());
	EXPECT_EQ(3U, dest.size());
	EXPECT_EQ(3, dest[2]);
}


TEST(TestByteWriter, writerOverViewDoesNotTrackByteBuffer) {
	auto dest = ByteBuffer<8>{};
	auto writer = ByteWriter{dest.storage()};

	EXPECT_TRUE(writer.write(uint8{1}).isOk());
	EXPECT_TRUE(dest.empty());
}


TEST(TestByteWriter, writeBigEndian) {
    byte bytes[8];

    {
        uint16 const value(1025);
        EXPECT_TRUE(ByteWriter(wrapMemory(bytes)).writeBE(value).isOk());
        EXPECT_EQ(static_cast<byte>(0x04), bytes[0]);
        EXPECT_EQ(static_cast<byte>(0x01), bytes[1]);
    }

    {
        uint32 const value(0x842da380);
        EXPECT_TRUE(ByteWriter(wrapMemory(bytes)).writeBE(value).isOk());
        EXPECT_EQ(static_cast<byte>(0x84), bytes[0]);
        EXPECT_EQ(static_cast<byte>(0x2d), bytes[1]);
        EXPECT_EQ(static_cast<byte>(0xa3), bytes[2]);
        EXPECT_EQ(static_cast<byte>(0x80), bytes[3]);
    }

    {
        uint64 const value(0x842da380e3426dff);
        EXPECT_TRUE(ByteWriter(wrapMemory(bytes)).writeBE(value).isOk());
        EXPECT_EQ(static_cast<byte>(0x84), bytes[0]);
        EXPECT_EQ(static_cast<byte>(0x2d), bytes[1]);
        EXPECT_EQ(static_cast<byte>(0xa3), bytes[2]);
        EXPECT_EQ(static_cast<byte>(0x80), bytes[3]);
        EXPECT_EQ(static_cast<byte>(0xe3), bytes[4]);
        EXPECT_EQ(static_cast<byte>(0x42), bytes[5]);
        EXPECT_EQ(static_cast<byte>(0x6d), bytes[6]);
        EXPECT_EQ(static_cast<byte>(0xff), bytes[7]);
    }
}


TEST(TestByteWriter, writeLittleEndian) {
    byte bytes[8];
    {
        uint16 const value(1025);
        EXPECT_TRUE(ByteWriter(wrapMemory(bytes)).writeLE(value).isOk());
        EXPECT_EQ(static_cast<byte>(0x01), bytes[0]);
        EXPECT_EQ(static_cast<byte>(0x04), bytes[1]);
    }

    {
        uint32 const value(1025);
        EXPECT_TRUE(ByteWriter(wrapMemory(bytes)).writeLE(value).isOk());
        EXPECT_EQ(static_cast<byte>(0x01), bytes[0]);
        EXPECT_EQ(static_cast<byte>(0x04), bytes[1]);
        EXPECT_EQ(static_cast<byte>(0x00), bytes[2]);
        EXPECT_EQ(static_cast<byte>(0x00), bytes[3]);
    }

    {
        uint64 const value(0x842da380e3426dff);
        EXPECT_TRUE(ByteWriter(wrapMemory(bytes)).writeLE(value).isOk());
        EXPECT_EQ(static_cast<byte>(0xff), bytes[0]);
        EXPECT_EQ(static_cast<byte>(0x6d), bytes[1]);
        EXPECT_EQ(static_cast<byte>(0x42), bytes[2]);
        EXPECT_EQ(static_cast<byte>(0xe3), bytes[3]);
        EXPECT_EQ(static_cast<byte>(0x80), bytes[4]);
        EXPECT_EQ(static_cast<byte>(0xa3), bytes[5]);
        EXPECT_EQ(static_cast<byte>(0x2d), bytes[6]);
        EXPECT_EQ(static_cast<byte>(0x84), bytes[7]);
    }
}


TEST(ByteWriter, limitPreservesCursorInvariant) {
	byte data[8]{};
	auto cursor = ByteWriter{wrapMemory(data)};
	ASSERT_TRUE(cursor.position(6));
	EXPECT_FALSE(cursor.limit(4));
	EXPECT_FALSE(cursor.limit(9));
	EXPECT_EQ(6U, cursor.position());
	EXPECT_EQ(8U, cursor.limit());
	EXPECT_EQ(2U, cursor.remaining());
	ASSERT_TRUE(cursor.limit(6));
	EXPECT_EQ(0U, cursor.remaining());
	EXPECT_FALSE(cursor.advance(1));
	ASSERT_TRUE(cursor.limit(7));
	auto moved = mv(cursor);
	EXPECT_EQ(0U, cursor.remaining());
	EXPECT_LE(cursor.limit(), cursor.capacity());
	EXPECT_EQ(1U, moved.remaining());
	ASSERT_TRUE(moved.advance(1));
	EXPECT_FALSE(moved.limit(6));
	EXPECT_EQ(moved.position(), moved.limit());
	EXPECT_LE(moved.limit(), moved.capacity());
}
