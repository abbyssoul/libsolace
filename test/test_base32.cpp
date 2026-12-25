/*
*  Copyright 2021 Ivan Ryabov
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
 * @file: test/test_base32.cpp
 ********************************************************************************/
#include <solace/base32.hpp>  // Class being tested

#include <solace/exception.hpp>
#include <gtest/gtest.h>


using namespace Solace;


TEST(TestBase32Hex, encodedSize) {
	EXPECT_EQ(0U, Base32hexEncoder::encodedSize(0));
	EXPECT_EQ(8U, Base32hexEncoder::encodedSize(1));
	EXPECT_EQ(8U, Base32hexEncoder::encodedSize(2));
	EXPECT_EQ(8U, Base32hexEncoder::encodedSize(3));
	EXPECT_EQ(8U, Base32hexEncoder::encodedSize(4));
	EXPECT_EQ(8U, Base32hexEncoder::encodedSize(5));
	EXPECT_EQ(16U, Base32hexEncoder::encodedSize(6));
}

TEST(TestBase32Hex, decodedSize) {
	const char* nullStr = nullptr;
	EXPECT_EQ(0U, Base32hexDecoder::decodedSize(wrapMemory(nullStr, 0)));
	EXPECT_EQ(1U, Base32hexDecoder::decodedSize(wrapMemory("CO======", 8)));
	EXPECT_EQ(2U, Base32hexDecoder::decodedSize(wrapMemory("CPNG====", 8)));
	EXPECT_EQ(3U, Base32hexDecoder::decodedSize(wrapMemory("CPNMU===", 8)));
	EXPECT_EQ(4U, Base32hexDecoder::decodedSize(wrapMemory("CPNMUOG=", 8)));
	EXPECT_EQ(5U, Base32hexDecoder::decodedSize(wrapMemory("CPNMUOJ1", 8)));
	EXPECT_EQ(6U, Base32hexDecoder::decodedSize(wrapMemory("CPNMUOJ1E8======", 16)));

	// Counter examples:
	EXPECT_EQ(0U, Base32hexDecoder::decodedSize(wrapMemory("", 0)));
	EXPECT_EQ(0U, Base32hexDecoder::decodedSize(wrapMemory("========", 8)));
	EXPECT_EQ(0U, Base32hexDecoder::decodedSize(wrapMemory("C=======", 8)));
}


TEST(TestBase32Hex, encoderWrite) {
	auto buffer = ByteBuffer<80>{};
	auto const plainText = StringLiteral{"foobar"}.view();

	{  // BASE32("") = ""
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexEncoder{writer}.write(plainText.slice(0, 0)));
		EXPECT_TRUE(writer.viewWritten().empty());
	}

	{  // BASE32("f") = "CO"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexEncoder{writer}.write(plainText.slice(0, 1)));
		EXPECT_EQ(StringLiteral{"CO======"}.view(), writer.viewWritten());
	}

	{  // BASE32("fo") = "CPNG"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexEncoder{writer}.write(plainText.slice(0, 2)));
		EXPECT_EQ(StringLiteral{"CPNG===="}.view(), writer.viewWritten());
	}

	{  // BASE32("foo") = "CPNMU"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexEncoder{writer}.write(plainText.slice(0, 3)));
		EXPECT_EQ(StringLiteral{"CPNMU==="}.view(), writer.viewWritten());
	}

	{  // BASE32("foob") = "CPNMUOG"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexEncoder{writer}.write(plainText.slice(0, 4)));
		EXPECT_EQ(StringLiteral{"CPNMUOG="}.view(), writer.viewWritten());
	}

	{  // BASE32("fooba") = "CPNMUOJ1"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexEncoder{writer}.write(plainText.slice(0, 5)));
		EXPECT_EQ(StringLiteral{"CPNMUOJ1"}.view(), writer.viewWritten());
	}

	{  // BASE32("foobar") = "CPNMUOJ1E8"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexEncoder{writer}.write(plainText.slice(0, 6)));
		EXPECT_EQ(StringLiteral{"CPNMUOJ1E8======"}.view(), writer.viewWritten());
	}

	{
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexEncoder{writer}.write(StringLiteral{"This is test message we want to encode"}.view()));
		EXPECT_EQ(StringLiteral{"AHK6ISP0D5PI0T35EDQ20RB5EDPM2PR541RMA83NC5N7883KDSG6ARJ3DTI6A==="}.view(),
								writer.viewWritten());
	}
}


TEST(TestBase32Hex, decoderWrite) {
	auto buffer = ByteBuffer<80>{};

	{  // BASE32("") = ""
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexDecoder{writer}.write(wrapMemory("", 0)));
		EXPECT_TRUE(writer.viewWritten().empty());
	}

	{  // BASE32("f") = "CO"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CO======"}.view()));
		EXPECT_EQ(wrapMemory("f", 1), writer.viewWritten());
	}

	{  // BASE32("fo") = "CPNG"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CPNG===="}.view()));
		EXPECT_EQ(wrapMemory("fo", 2), writer.viewWritten());
	}

	{  // BASE32("foo") = "CPNMU==="
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CPNMU==="}.view()));
		EXPECT_EQ(wrapMemory("foo", 3), writer.viewWritten());
	}

	{  // BASE32("foob") = "CPNMUOG="
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CPNMUOG="}.view()));
		EXPECT_EQ(wrapMemory("foob", 4), writer.viewWritten());
	}

	{  // BASE32("fooba") = "CPNMUOJ1"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CPNMUOJ1"}.view()));
		EXPECT_EQ(wrapMemory("fooba", 5), writer.viewWritten());
	}

	{  // BASE32("foobar") = "CPNMUOJ1E8======"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CPNMUOJ1E8======"}.view()));
		EXPECT_EQ(wrapMemory("foobar", 6), writer.viewWritten());
	}

	{
		auto writer = ByteWriter{buffer};
		auto const encoded = StringLiteral{"AHK6ISP0D5PI0T35EDQ20RB5EDPM2PR541RMA83NC5N7883KDSG6ARJ3DTI6A==="};
		EXPECT_TRUE(Base32hexDecoder{writer}.write(encoded.view()));
		EXPECT_EQ(StringLiteral{"This is test message we want to encode"}.view(),
				  writer.viewWritten());
	}
}


TEST(TestBase32Hex, encodingView) {
	byte const messageData[] = {0x4d, 0x88, 0xe1, 0x5b, 0x60, 0xf4, 0x86, 0xe4, 0x28, 0x41, 0x2d, 0xc9};
	auto const plainText = wrapMemory(messageData);
	auto const cipherText = StringLiteral{"9M4E2MR0UI3E8A215N4G===="};

	StringView::size_type j = 0;
	for (auto i : base32hexEncode(plainText)) {
		ASSERT_GT(i.size(), 0U);
		auto const next = narrow_cast<StringView::size_type>(j + i.size());
		EXPECT_EQ(cipherText.substring(j, next).view(), i.data());
		j = next;
	}

	EXPECT_EQ(cipherText.size(), j);
}


TEST(TestBase32Hex, decodingView) {
	auto plainText = StringLiteral{"AHK6ISP0D5PI0T35EDQ20RB5EDPM2PR541RMA83NC5N7883KDSG6ARJ3DTI6A==="};
	auto cipherText = StringLiteral{"This is test message we want to encode"};

	StringView::size_type j = 0;
	for (auto const i : base32hexDecode(plainText.view())) {
		ASSERT_GT(i.size(), 0U);
		auto const next = narrow_cast<StringView::size_type>(j + i.size());
		EXPECT_EQ(cipherText.substring(j, next).view(), i.data());
		j = next;
	}

	EXPECT_EQ(cipherText.size(), j);
}


TEST(TestBase32Hex, decoderAcceptsLowerCase) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};

	EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"cpnmuoj1"}.view()));
	EXPECT_EQ(wrapMemory("fooba", 5), writer.viewWritten());
}


TEST(TestBase32Hex, decodingInputOfInvalidSizeErrors) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};
	auto decoder = Base32hexDecoder{writer};

	EXPECT_TRUE(decoder.write(StringLiteral{"CO"}.view()).isError());
	EXPECT_TRUE(decoder.write(StringLiteral{"CPNMUOJ1E8"}.view()).isError());
	EXPECT_TRUE(writer.viewWritten().empty());
}


TEST(TestBase32Hex, decodingInvalidCharacterErrors) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};
	auto decoder = Base32hexDecoder{writer};

	EXPECT_TRUE(decoder.write(StringLiteral{"CPNMUOJW"}.view()).isError());  // W is not in the alphabet
	EXPECT_TRUE(decoder.write(StringLiteral{"CPN MUOJ"}.view()).isError());
}


TEST(TestBase32Hex, decodingInvalidPaddingErrors) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};
	auto decoder = Base32hexDecoder{writer};

	EXPECT_TRUE(decoder.write(StringLiteral{"C======="}.view()).isError());  // 1 character encodes no whole byte
	EXPECT_TRUE(decoder.write(StringLiteral{"CPN====="}.view()).isError());
	EXPECT_TRUE(decoder.write(StringLiteral{"========"}.view()).isError());
	EXPECT_TRUE(decoder.write(StringLiteral{"CO=G===="}.view()).isError());  // Padding in the middle
}


TEST(TestBase32Hex, decodingPaddingBeforeEndErrors) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};

	EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CO======CO======"}.view()).isError());
}


TEST(TestBase32Hex, decodingPartialMessage) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};

	// First block is valid, second is not: the first block is still written
	EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CPNMUOJ1!PNMUOJ1"}.view()).isError());
	EXPECT_EQ(wrapMemory("fooba", 5), writer.viewWritten());
}


TEST(TestBase32Hex, decodingIntoSmallerBufferErrors) {
	auto buffer = ByteBuffer<3>{};
	auto writer = ByteWriter{buffer};

	EXPECT_TRUE(Base32hexDecoder{writer}.write(StringLiteral{"CPNMUOJ1"}.view()).isError());
}


TEST(TestBase32Hex, decodingIteratorInvalidBlockIsEmpty) {
	auto const encodedText = StringLiteral{"CPNMUOJ1!PNMUOJ1CPN"};

	auto decoded = base32hexDecode(encodedText.view());
	auto i = decoded.begin();
	EXPECT_EQ(5U, (*i).size());

	++i;  // Invalid character
	EXPECT_TRUE((*i).empty());

	++i;  // Incomplete block
	EXPECT_NE(decoded.end(), i);
	EXPECT_TRUE((*i).empty());

	++i;
	EXPECT_EQ(decoded.end(), i);
}


TEST(TestBase32Hex, roundTripAllByteValues) {
	byte data[256];
	for (int i = 0; i < 256; ++i) {
		data[i] = static_cast<byte>(i);
	}

	auto encoded = ByteBuffer<416>{};
	auto encodedWriter = ByteWriter{encoded};
	ASSERT_TRUE(Base32hexEncoder{encodedWriter}.write(wrapMemory(data)));
	EXPECT_EQ(Base32hexEncoder::encodedSize(256), encoded.size());

	auto decoded = ByteBuffer<256>{};
	auto decodedWriter = ByteWriter{decoded};
	ASSERT_TRUE(Base32hexDecoder{decodedWriter}.write(encoded.data()));
	EXPECT_EQ(wrapMemory(data), decoded.data());
}

TEST(TestBase32Hex, virtualEncodedSize) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};

	Base32hexEncoder encoder{writer};
	Encoder const& encBase = encoder;
	EXPECT_EQ(8U, encBase.encodedSize(wrapMemory("fooba", 5)));

	Base32hexDecoder decoder{writer};
	Encoder const& decBase = decoder;
	EXPECT_EQ(5U, decBase.encodedSize(StringLiteral{"CPNMUOJ1"}.view()));
}
