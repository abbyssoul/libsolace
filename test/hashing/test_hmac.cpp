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
 * @file: test/hashing/test_hmac.cpp
 *******************************************************************************/
#include <solace/hashing/hmac.hpp>  // Class being tested
#include <solace/output_utils.hpp>

#include <gtest/gtest.h>

#include <string>


using namespace Solace;
using namespace Solace::hashing;


namespace {

MemoryView
bytesOf(std::string const& text) {
	return wrapMemory(text.data(), text.size());
}

std::string
toHex(MemoryView bytes) {
	static char const digits[] = "0123456789abcdef";
	std::string       result;
	for (auto const value : bytes) {
		result += digits[value >> 4];
		result += digits[value & 0xF];
	}

	return result;
}

std::string
countingKey() {
	std::string key;
	for (char i = 1; i <= 25; ++i) {
		key += i;
	}

	return key;
}

}  // namespace


// Cases 1-4, 6 and 7 of RFC 4231. Case 5 is about shortened tags, which are not supported.
TEST(TestHmacSha256, signsAsTheStandardSays) {
	struct {
		std::string key;
		std::string message;
		char const* tag{nullptr};
	} const cases[] = {
		{std::string(20, '\x0b'),
		 "Hi There",
		 "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7"},
		{"Jefe",
		 "what do ya want for nothing?",
		 "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"},
		{std::string(20, '\xaa'),
		 std::string(50, '\xdd'),
		 "773ea91e36800e46854db8ebd09181a72959098b3ef8c122d9635514ced565fe"},
		{countingKey(),
		 std::string(50, '\xcd'),
		 "82558a389a443c0ea4cc819899f2083a85f0faa3e578f8077a2e3ff46729665b"},
		{std::string(131, '\xaa'),
		 "Test Using Larger Than Block-Size Key - Hash Key First",
		 "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54"},
		{std::string(131, '\xaa'),
		 "This is a test using a larger than block-size key and a larger than block-size data. "
		 "The key needs to be hashed before being used by the HMAC algorithm.",
		 "9b09ffa71b942fcb27635fbcd5b0e944bfdc63644f0713938a7f51535c3a35e2"},
	};

	for (auto const& test : cases) {
		HmacSha256 const hmac{bytesOf(test.key)};
		auto const       tag = hmac.sign(bytesOf(test.message));
		EXPECT_EQ(test.tag, toHex(tag.data())) << test.message;
		EXPECT_TRUE(hmac.verify(bytesOf(test.message), tag.data())) << test.message;
	}
}


TEST(TestHmacSha256, preparedKeyCanBeUsedAgain) {
	HmacSha256 const hmac{bytesOf("Jefe")};
	auto const       first = toHex(hmac.sign(bytesOf("one")).data());

	EXPECT_NE(first, toHex(hmac.sign(bytesOf("two")).data()));
	EXPECT_EQ(first, toHex(hmac.sign(bytesOf("one")).data()));
}


TEST(TestHmacSha256, emptyKeyAndMessage) {
	EXPECT_EQ("b613679a0814d9ec772f95d778c35fc5ff1697c493715653c6c712144292c5ad",
			  toHex(HmacSha256{MemoryView{}}.sign(MemoryView{}).data()));
}


TEST(TestHmacSha256, everyChangedBitIsNoticed) {
	std::string const message{"It is me"};
	HmacSha256 const  hmac{bytesOf("secret")};
	auto const        tag = hmac.sign(bytesOf(message));

	for (size_t bit = 0; bit < 8 * HmacSha256::TagSize; ++bit) {
		auto wrong = tag;
		wrong.data()[bit / 8] ^= static_cast<byte>(1U << (bit % 8));
		EXPECT_FALSE(hmac.verify(bytesOf(message), wrong.data())) << bit;
	}
	EXPECT_FALSE(hmac.verify(bytesOf("It is Me"), tag.data()));
	EXPECT_FALSE(HmacSha256{bytesOf("Secret")}.verify(bytesOf(message), tag.data()));
}


TEST(TestHmacSha256, incompleteTagIsRefused) {
	HmacSha256 const hmac{bytesOf("secret")};
	auto const       tag = hmac.sign(bytesOf("message"));

	EXPECT_FALSE(hmac.verify(bytesOf("message"), MemoryView{}));
	EXPECT_FALSE(hmac.verify(bytesOf("message"), tag.data().slice(0, HmacSha256::TagSize - 1)));
}
