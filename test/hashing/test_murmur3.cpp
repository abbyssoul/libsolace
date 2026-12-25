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
 * @file: test/hashing/test_murmur3.cpp
*******************************************************************************/
#include <solace/hashing/murmur3.hpp>  // Class being tested
#include <solace/output_utils.hpp>

#include <gtest/gtest.h>

#include <cstring>  // memcpy

using namespace Solace;
using namespace Solace::hashing;


TEST(TestHashingMurmur3, testAlgorithmName) {
	EXPECT_EQ(StringLiteral("MURMUR3-32"), Murmur3_32(0).algorithm());
	EXPECT_EQ(StringLiteral("MURMUR3-128"), Murmur3_128(0).algorithm());
}

TEST(TestHashingMurmur3, hashEmptyMessage32) {
    char message[] = "";
    EXPECT_EQ(std::initializer_list<byte>({0x0, 0x0, 0x0, 0x0}),
                            Murmur3_32(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashEmptyMessage128) {
    char message[] = "";
    EXPECT_EQ(std::initializer_list<byte>({0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                                        0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0}),
                            Murmur3_128(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashSingleLetter32) {
    char message[] = "a";
    EXPECT_EQ(std::initializer_list<byte>({0x3c, 0x25, 0x69, 0xb2}),
                            Murmur3_32(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashSingleLetter128) {
    char message[] = "a";
    EXPECT_EQ(std::initializer_list<byte>({0x89, 0x78, 0x59, 0xf6, 0x65, 0x55, 0x55, 0x85,
                                        0x5a, 0x89, 0x0e, 0x51, 0x48, 0x3a, 0xb5, 0xe6}),
                            Murmur3_128(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashABC32) {
    char message[] = "abc";
    EXPECT_EQ(std::initializer_list<byte>({0xB3, 0xDD, 0x93, 0xFA}),
                            Murmur3_32(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashABC128) {
    char message[] = "abc";
    EXPECT_EQ(std::initializer_list<byte>({0x67, 0x78, 0xad, 0x3f, 0x3f, 0x3f, 0x96, 0xb4,
                                        0x52, 0x2d, 0xca, 0x26, 0x41, 0x74, 0xa2, 0x3b}),
                            Murmur3_128(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashMessageDigest32) {
	EXPECT_EQ(32U, Murmur3_32(0).digestLength());

    char message[] = "message digest";
    EXPECT_EQ(std::initializer_list<byte>({0x63, 0x8F, 0x41, 0x69}),
                            Murmur3_32(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashMessageDigest128) {
	EXPECT_EQ(128U, Murmur3_128(0).digestLength());

    char message[] = "message digest";
    EXPECT_EQ(std::initializer_list<byte>({0xfc, 0x7d, 0x14, 0x76, 0x2d, 0x2c, 0x5d, 0x87,
                                        0x39, 0x6f, 0xbc, 0x12, 0x2a, 0xb0, 0x22, 0xf6}),
                            Murmur3_128(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashAlphabet32) {
    char message[] = "abcdefghijklmnopqrstuvwxyz";
    EXPECT_EQ(std::initializer_list<byte>({0xa3, 0x4e, 0x03, 0x6d}),
                            Murmur3_32(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashAlphabet128) {
    char message[] = "abcdefghijklmnopqrstuvwxyz";
    EXPECT_EQ(std::initializer_list<byte>({0xa9, 0x4a, 0x6f, 0x51, 0x7e, 0x9d, 0x9c, 0x74,
                                        0x29, 0xd5, 0xa7, 0xb6, 0x89, 0x9c, 0xad, 0xe9}),
                            Murmur3_128(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashAlphanum32) {
    char message[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    EXPECT_EQ(std::initializer_list<byte>({0xa2, 0x7a, 0xf3, 0x9b}),
                            Murmur3_32(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashAlphanum128) {
    char message[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    EXPECT_EQ(std::initializer_list<byte>({0x3b, 0x3e, 0xd7, 0x5f, 0x32, 0x1f, 0x99, 0x49,
                                        0xbc, 0xb9, 0xce, 0xa9, 0x3c, 0xd2, 0xad, 0xcb}),
                            Murmur3_128(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hashNumbers32) {
    char message[] = "12345678901234567890123456789012345678901234567890123456789012345678901234567890";
    EXPECT_EQ(std::initializer_list<byte>({0xf8, 0xe0, 0x52, 0x87}),
                            Murmur3_32(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, unalignedInputHashesTheSame) {
	char const message[] = "12345678901234567890123456789012345678901234567890123456789012345678901234567890";
	constexpr auto length = sizeof(message) - 1;

	// Same bytes at an odd address: block reads must not depend on alignment.
	char shifted[sizeof(message) + 1];
	std::memcpy(shifted + 1, message, length);

	EXPECT_EQ(Murmur3_32(0).update(wrapMemory(message, length)).digest(),
			  Murmur3_32(0).update(wrapMemory(shifted + 1, length)).digest());
	EXPECT_EQ(Murmur3_128(0).update(wrapMemory(message, length)).digest(),
			  Murmur3_128(0).update(wrapMemory(shifted + 1, length)).digest());
}

TEST(TestHashingMurmur3, hashNumbers128) {
    char message[] = "12345678901234567890123456789012345678901234567890123456789012345678901234567890";
    EXPECT_EQ(std::initializer_list<byte>({0xee, 0x6a, 0x87, 0xa4, 0x7f, 0x06, 0x63, 0x91,
                                        0xab, 0xf5, 0xd5, 0xa2, 0x27, 0xca, 0x4f, 0x77}),
                            Murmur3_128(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}

TEST(TestHashingMurmur3, hash15ByteTail128) {
	char const message[] = "123456789012345";
	EXPECT_EQ(std::initializer_list<byte>({0xd6, 0xcf, 0xaf, 0xa2, 0xae, 0x01, 0x70, 0x88,
										   0xb3, 0x01, 0x08, 0x4f, 0x36, 0x26, 0xc3, 0x1e}),
			  Murmur3_128(0).update(wrapMemory(message, sizeof(message) - 1)).digest());
}
