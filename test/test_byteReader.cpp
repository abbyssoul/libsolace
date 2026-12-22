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
 * @file: test/test_readBuffer.cpp
 ********************************************************************************/
#include <solace/byteReader.hpp>  // Class being tested

#include <gtest/gtest.h>
#include "typeDesign.hpp"

using namespace Solace;

static_assert(IsMoveOnly<ByteReader>, "ByteReader may own the resource it reads from");


using size_type = ByteReader::size_type;


TEST(TestReadBuffer, defaultConstructedBufferIsEmpty) {
    ByteReader buffer;

	EXPECT_EQ(0U, buffer.capacity());
	EXPECT_EQ(0U, buffer.limit());
	EXPECT_EQ(0U, buffer.position());
}


TEST(TestReadBuffer, constructFromImmutableMemory) {
    byte const bytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};
    constexpr size_type testSize = sizeof (bytes);

    ByteReader buffer(wrapMemory(bytes));
    EXPECT_EQ(testSize, buffer.capacity());
    EXPECT_EQ(testSize, buffer.limit());
	EXPECT_EQ(0U, buffer.position());
}

TEST(TestReadBuffer, constructFromMutableMemory) {
    byte bytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};
    constexpr size_type testSize = sizeof (bytes);

    MutableMemoryView memView = wrapMemory(bytes);

	ByteReader buffer(mv(memView));
    EXPECT_EQ(testSize, buffer.capacity());
    EXPECT_EQ(testSize, buffer.limit());
	EXPECT_EQ(0U, buffer.position());
}


TEST(TestReadBuffer, testPositioning) {
    const byte bytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};

    ByteReader buffer(wrapMemory(bytes));

    // We can re-position safely
    EXPECT_TRUE(buffer.position(4).isOk());
    EXPECT_EQ(size_type(4), buffer.position());
    EXPECT_TRUE(buffer.position(0).isOk());
	EXPECT_EQ(0U, buffer.position());
    // Can't go beyond the limit
    EXPECT_TRUE(buffer.position(buffer.limit() + 3).isError());

	EXPECT_EQ(0U, buffer.position());
    EXPECT_TRUE(buffer.advance(5).isOk());
    EXPECT_EQ(size_type(5), buffer.position());

    // It's ok to got to the end of the world... err the end of the buffer.
	EXPECT_TRUE(buffer.position(buffer.limit()).isOk());
    // ..but not beyond
    EXPECT_TRUE(buffer.advance(1).isError());
}

TEST(TestReadBuffer, testGetByte) {
    const byte srcBytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};
    ByteReader buffer(wrapMemory(srcBytes));

    size_type i = 0;
    for (auto b : srcBytes) {
        auto const value = buffer.get(i++);
        EXPECT_TRUE(value.isOk());
        EXPECT_EQ(b, value.unwrap());
    }

    for (auto b : srcBytes) {
        auto const value = buffer.get();
        EXPECT_TRUE(value.isOk());
        EXPECT_EQ(b, value.unwrap());
    }

    EXPECT_EQ(buffer.limit(), buffer.position());
    EXPECT_TRUE(buffer.get().isError());
}


TEST(TestReadBuffer, testByteRead) {
    const byte bytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};
    constexpr size_type kTestSize = sizeof(bytes);
    byte readBytes[kTestSize];

    ByteReader buffer(wrapMemory(bytes));

    for (size_type i = 0; i < kTestSize; ++i) {
        buffer.read(&(readBytes[i]));
    }

    // Check that we read all
    EXPECT_EQ(buffer.limit(), buffer.position());

    for (size_type i = 0; i < sizeof(readBytes); ++i) {
        EXPECT_EQ(bytes[i], readBytes[i]);
    }
}


TEST(TestReadBuffer, read0BytesIsAlwaysOk) {
	const byte srcBytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};
	auto reader = ByteReader{wrapMemory(srcBytes)};

	byte readBuffer[1] = { 148 };
	EXPECT_TRUE(reader.read(wrapMemory(readBuffer, 0)).isOk());

	EXPECT_EQ(0U, reader.position());
	EXPECT_EQ(148, readBuffer[0]);
}


TEST(TestReadBuffer, read0BytesFromEmptyBufferIsOk) {
	const byte srcBytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};
	ByteReader reader{wrapMemory(srcBytes, 0)};

	byte readBuffer[1] = { 148 };
	EXPECT_TRUE(reader.read(wrapMemory(readBuffer, 0)).isOk());

	EXPECT_EQ(0U, reader.position());
	EXPECT_EQ(148, readBuffer[0]);
}


TEST(TestReadBuffer, testReadIntoBuffer) {
    byte const srcBytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};
    constexpr size_type testSize = sizeof(srcBytes);

    byte destBuffer[128];
    constexpr size_type readBufferChunk = 3;

    ByteReader buffer(wrapMemory(srcBytes));
    MutableMemoryView destView = wrapMemory(destBuffer);

	EXPECT_TRUE(buffer.read(destView.slice(0, readBufferChunk)).isOk());
    for (size_type i = 0; i < readBufferChunk; ++i) {
        EXPECT_EQ(srcBytes[i], destBuffer[i]);
    }

    // Make sure read updated the position
    EXPECT_EQ(readBufferChunk, buffer.position());

    // Attempting to read more data then there is the buffer
	EXPECT_TRUE(buffer.read(destView.slice(0, testSize)).isError());
}

TEST(TestReadBuffer, readFromOffsetRejectsOutOfRange) {
	byte const srcBytes[] = {'a', 'b', 'c', 'd'};
	byte readBuffer[2];

	ByteReader buffer{wrapMemory(srcBytes)};

	EXPECT_TRUE(buffer.read(2, wrapMemory(readBuffer)).isOk());
	EXPECT_TRUE(buffer.read(3, wrapMemory(readBuffer)).isError());
	EXPECT_TRUE(buffer.read(5, wrapMemory(readBuffer)).isError());
	// offset + size would wrap around: must not pass the bounds check.
	EXPECT_TRUE(buffer.read(static_cast<ByteReader::size_type>(-1), wrapMemory(readBuffer)).isError());
}

TEST(TestReadBuffer, testReadFromOffset) {
    byte const srcBytes[] = {'a', 'b', 'c', 0, 'd', 'f', 'g'};
    constexpr size_type testSize = sizeof(srcBytes);

    byte readBuffer[128];
	constexpr size_type const readBufferChunk = 3;

	MutableMemoryView destView{wrapMemory(readBuffer)};
	ByteReader buffer{wrapMemory(srcBytes)};

    // Read data from an offset
	EXPECT_TRUE(buffer.read(4, destView.slice(0, readBufferChunk)).isOk());
    for (size_type i = 0; i < readBufferChunk; ++i) {
        EXPECT_EQ(srcBytes[4 + i], readBuffer[i]);
    }

    // Make sure we have not moved position
	EXPECT_EQ(0U, buffer.position());

    // We can't read more data than there is in the buffer
	EXPECT_TRUE(buffer.read(testSize - 3, destView.slice(0, 12)).isError());

    // We can't read from the offset beyond the buffer size either
	EXPECT_TRUE(buffer.read(testSize + 3, destView.slice(0, 2)).isError());
}


TEST(TestReadBuffer, readBigEndian) {
    byte const bytes[] =   {0x84, 0x2d, 0xa3, 0x80,
                            0xe3, 0x42, 0x6d, 0xff};

    uint8 const expected8(0x84);
    uint16 const expected16(0x842d);
    uint32 const expected32(0x842da380);
    uint64 const expected64(0x842da380e3426dff);

    {
        uint8 result;
        EXPECT_TRUE(ByteReader(wrapMemory(bytes)).readBE(result).isOk());
        EXPECT_EQ(expected8, result);
    }
    {
        uint16 result;
        EXPECT_TRUE(ByteReader(wrapMemory(bytes)).readBE(result).isOk());
        EXPECT_EQ(expected16, result);
    }

    {
        uint32 result;
        EXPECT_TRUE(ByteReader(wrapMemory(bytes)).readBE(result).isOk());
        EXPECT_EQ(expected32, result);
    }

    {
        uint64 result;
        EXPECT_TRUE(ByteReader(wrapMemory(bytes)).readBE(result).isOk());
        EXPECT_EQ(expected64, result);
    }
}


TEST(TestReadBuffer, readLittleEndian) {
    byte const bytes[] =   {0x01, 0x04, 0x00, 0x00,
                            0xe3, 0x42, 0x6d, 0xff};

    uint8 const expected8(0x01);
    uint16 const expected16(1025);
    uint32 const expected32(1025);
    uint64 const expected64(0xff6d42e300000401);

    {
        uint8 result;
        EXPECT_TRUE(ByteReader(wrapMemory(bytes)).readLE(result).isOk());
        EXPECT_EQ(expected8, result);
    }
    {
        uint16 result;
        EXPECT_TRUE(ByteReader(wrapMemory(bytes)).readLE(result).isOk());
        EXPECT_EQ(expected16, result);
    }

    {
        uint32 result;
        EXPECT_TRUE(ByteReader(wrapMemory(bytes)).readLE(result).isOk());
        EXPECT_EQ(expected32, result);
    }

    {
        uint64 result;
        EXPECT_TRUE(ByteReader(wrapMemory(bytes)).readLE(result).isOk());
        EXPECT_EQ(expected64, result);
    }
}


TEST(TestReadBuffer, fromByteBufferReadsOnlyItsData) {
	auto source = ByteBuffer<16>{};
	source.write({1, 2, 3});

	auto reader = ByteReader{source};
	EXPECT_EQ(3U, reader.limit());
	EXPECT_EQ(3U, reader.remaining());
	EXPECT_EQ(0U, reader.position());

	byte dest[4];
	EXPECT_TRUE(reader.read(wrapMemory(dest)).isError());
	EXPECT_TRUE(reader.read(wrapMemory(dest).slice(0, 3)).isOk());
	EXPECT_EQ(1, dest[0]);
	EXPECT_EQ(3, dest[2]);
	EXPECT_FALSE(reader.hasRemaining());
}


TEST(TestReadBuffer, readIntoByteBuffer) {
	byte const src[] = {1, 2, 3, 4, 5, 6, 7};
	auto reader = ByteReader{wrapMemory(src)};
	auto chunk = ByteBuffer<3>{};

	auto result = reader.read(chunk);
	ASSERT_TRUE(result.isOk());
	EXPECT_EQ(3U, *result);
	EXPECT_EQ(3U, chunk.size());
	EXPECT_EQ(1, chunk[0]);
	EXPECT_EQ(3, chunk[2]);

	result = reader.read(chunk);
	ASSERT_TRUE(result.isOk());
	EXPECT_EQ(3U, *result);
	EXPECT_EQ(4, chunk[0]);

	// Last read is partial
	result = reader.read(chunk);
	ASSERT_TRUE(result.isOk());
	EXPECT_EQ(1U, *result);
	EXPECT_EQ(1U, chunk.size());
	EXPECT_EQ(7, chunk[0]);

	// Nothing left to read
	result = reader.read(chunk);
	ASSERT_TRUE(result.isOk());
	EXPECT_EQ(0U, *result);
	EXPECT_TRUE(chunk.empty());
}


TEST(ByteReader, limitPreservesCursorInvariant) {
	byte data[8]{};
	auto cursor = ByteReader{wrapMemory(data)};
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

TEST(ByteReader, exactReadsRespectLimitAndRollbackOnFailure) {
	byte data[] = {1, 2, 3, 4};
	auto reader = ByteReader{wrapMemory(data)};
	ASSERT_TRUE(reader.position(1));
	ASSERT_TRUE(reader.limit(3));
	EXPECT_FALSE(reader.readExact(3));
	EXPECT_EQ(1U, reader.position());
	auto child = reader.readExact(2).moveResult();
	EXPECT_EQ(3U, reader.position());
	EXPECT_EQ(2U, child.capacity());
	data[1] = 5;
	EXPECT_EQ(5, child.get().unwrap());
	EXPECT_EQ(3, child.get().unwrap());
	EXPECT_FALSE(child.get());
	EXPECT_TRUE(reader.readExact(0));
	EXPECT_EQ(3U, reader.position());
}
