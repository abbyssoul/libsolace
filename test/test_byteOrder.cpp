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
 *	@file test/test_byteOrder.cpp
 *	@brief		Test suit for byte order loads and stores
 ******************************************************************************/
#include <solace/details/byteOrder.hpp>    // Class being tested.
#include <solace/memoryView.hpp>

#include <gtest/gtest.h>

using namespace Solace;
using namespace Solace::details;

static_assert(isBigendian() == IsBigEndianHost, "isBigendian() is a compile-time constant");


TEST(TestByteOrder, byteSwapReversesBytes) {
	EXPECT_EQ(0x3412U, byteSwap(uint16{0x1234}));
	EXPECT_EQ(0x78563412U, byteSwap(uint32{0x12345678}));
	EXPECT_EQ(0xEFCDAB8967452301ULL, byteSwap(uint64{0x0123456789ABCDEFULL}));
}

TEST(TestByteOrder, loadsReadTheNamedByteOrder) {
	byte const bytes[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};

	EXPECT_EQ(0x0201U, loadLE<uint16>(bytes));
	EXPECT_EQ(0x0102U, loadBE<uint16>(bytes));
	EXPECT_EQ(0x04030201U, loadLE<uint32>(bytes));
	EXPECT_EQ(0x01020304U, loadBE<uint32>(bytes));
	EXPECT_EQ(0x0807060504030201ULL, loadLE<uint64>(bytes));
	EXPECT_EQ(0x0102030405060708ULL, loadBE<uint64>(bytes));
}

TEST(TestByteOrder, loadsWorkAtUnalignedAddresses) {
	byte const bytes[] = {0xFF, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};

	EXPECT_EQ(0x04030201U, loadLE<uint32>(bytes + 1));
	EXPECT_EQ(0x0102030405060708ULL, loadBE<uint64>(bytes + 1));
}

TEST(TestByteOrder, storesRoundTripWithLoads) {
	byte bytes[9] = {};

	storeBE(bytes + 1, uint32{0xA1B2C3D4});
	EXPECT_EQ(0xA1, bytes[1]);
	EXPECT_EQ(0xD4, bytes[4]);
	EXPECT_EQ(0xA1B2C3D4U, loadBE<uint32>(bytes + 1));

	storeLE(bytes + 1, uint64{0x1122334455667788ULL});
	EXPECT_EQ(0x88, bytes[1]);
	EXPECT_EQ(0x11, bytes[8]);
	EXPECT_EQ(0x1122334455667788ULL, loadLE<uint64>(bytes + 1));
}
