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
 * @file: test/test_base16.cpp
 ********************************************************************************/
#include <solace/base16.hpp>  // Class being tested

#include <solace/exception.hpp>
#include <gtest/gtest.h>

using namespace Solace;


TEST(TestBase16, encodedSize) {
	EXPECT_EQ(0U, Base16Encoder::encodedSize(0));
	EXPECT_EQ(2U, Base16Encoder::encodedSize(1));
	EXPECT_EQ(4U, Base16Encoder::encodedSize(2));
	EXPECT_EQ(6U, Base16Encoder::encodedSize(3));
	EXPECT_EQ(8U, Base16Encoder::encodedSize(4));
	EXPECT_EQ(10U, Base16Encoder::encodedSize(5));
	EXPECT_EQ(12U, Base16Encoder::encodedSize(6));
}

TEST(TestBase16, decodedSize) {
	EXPECT_EQ(0U, Base16Decoder::decodedSize(0));
	EXPECT_EQ(0U, Base16Decoder::decodedSize(1));
	EXPECT_EQ(1U, Base16Decoder::decodedSize(2));
	EXPECT_EQ(1U, Base16Decoder::decodedSize(3));
	EXPECT_EQ(2U, Base16Decoder::decodedSize(4));
	EXPECT_EQ(2U, Base16Decoder::decodedSize(5));
	EXPECT_EQ(3U, Base16Decoder::decodedSize(6));
}

TEST(TestBase16, encoderWrite) {
	auto buffer = ByteBuffer<80>{};
	auto const plainText = StringLiteral{"foobar"}.view();

	{  // BASE16("") = ""
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Encoder{writer}.write(plainText.slice(0, 0)));
		EXPECT_TRUE(writer.viewWritten().empty());
	}

    {  // BASE16("f") = "66"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Encoder{writer}.write(plainText.slice(0, 1)));
		EXPECT_EQ(wrapMemory("66", 2), writer.viewWritten());
	}

    {  // BASE16("fo") = "666F"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Encoder{writer}.write(plainText.slice(0, 2)));
    	EXPECT_EQ(wrapMemory("666f", 4), writer.viewWritten());
	}

    {  // BASE16("foo") = "666F6F"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Encoder{writer}.write(plainText.slice(0, 3)));
    	EXPECT_EQ(wrapMemory("666f6f", 6), writer.viewWritten());
	}

    {  // BASE16("foob") = "666F6F62"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Encoder{writer}.write(plainText.slice(0, 4)));
    	EXPECT_EQ(wrapMemory("666f6f62", 8), writer.viewWritten());
	}

    {  // BASE16("fooba") = "666F6F6261"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Encoder{writer}.write(plainText.slice(0, 5)));
    	EXPECT_EQ(wrapMemory("666f6f6261", 10), writer.viewWritten());
	}

    {  // BASE16("foobar") = "666F6F626172"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Encoder{writer}.write(plainText.slice(0, 6)));
    	EXPECT_EQ(wrapMemory("666f6f626172", 12), writer.viewWritten());
	}


	{
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Encoder{writer}.write(wrapMemory("This is test message we want to encode", 38)));
		EXPECT_EQ(wrapMemory("546869732069732074657374206d6573736167652077652077616e7420746f20656e636f6465", 76),
				  writer.viewWritten());
	}
}


TEST(TestBase16, encodingView) {
	auto const plainText = StringLiteral{"This is test message we want to encode"};
	auto const cipherText = StringLiteral{"546869732069732074657374206d6573736167652077652077616e7420746f20656e636f6465"};

	StringView::size_type j = 0;
	for (auto i : base16Encode(plainText.view())) {
		auto const next = narrow_cast<StringView::size_type>(j + 2);
		EXPECT_EQ(cipherText.substring(j, next).view(), i.data());
		j = next;
	}

	EXPECT_EQ(cipherText.size(), j);
}


TEST(TestBase16, decoderWrite) {
	auto buffer = ByteBuffer<80>{};

    {  // BASE16("") = ""
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Decoder{writer}.write(wrapMemory("", 0)));
		EXPECT_TRUE(writer.viewWritten().empty());
	}

    {  // BASE16("f") = "66"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Decoder{writer}.write(wrapMemory("66", 2)));
		EXPECT_EQ(wrapMemory("f", 1), writer.viewWritten());
	}

    {  // BASE16("fo") = "666F"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Decoder{writer}.write(wrapMemory("666F", 4)));
    	EXPECT_EQ(wrapMemory("fo", 2), writer.viewWritten());
	}

    {  // BASE16("foo") = "666F6F"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Decoder{writer}.write(wrapMemory("666F6F", 6)));
    	EXPECT_EQ(wrapMemory("foo", 3), writer.viewWritten());
	}

    {  // BASE16("foob") = "666F6F62"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Decoder{writer}.write(wrapMemory("666F6F62", 8)));
		EXPECT_EQ(wrapMemory("foob", 4), writer.viewWritten());
	}

    {  // BASE16("fooba") = "666F6F6261"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Decoder{writer}.write(wrapMemory("666F6F6261", 10)));
		EXPECT_EQ(wrapMemory("fooba", 5), writer.viewWritten());
	}

    {  // BASE16("foobar") = "666F6F626172"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Decoder{writer}.write(wrapMemory("666F6F626172", 12)));
		EXPECT_EQ(wrapMemory("foobar", 6), writer.viewWritten());
	}

	{
		auto plainText = wrapMemory("546869732069732074657374206D6573736167652077652077616E7420746F20656E636F6465", 76);
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base16Decoder{writer}.write(plainText));
		EXPECT_EQ(wrapMemory("This is test message we want to encode", 38),
				  writer.viewWritten());
	}
}


TEST(TestBase16, decodingOddNumberOfBytes) {
	auto buffer = ByteBuffer<80>{};

	{  // BASE16("f") = "66"
		auto writer = ByteWriter{buffer};
		auto decoder = Base16Decoder{writer};

		EXPECT_TRUE(decoder.write(wrapMemory("6", 1)).isError());
		EXPECT_EQ(0U, writer.viewWritten().size());
	}

	{  // BASE16("fo") = "666F"
		auto writer = ByteWriter{buffer};
		auto decoder = Base16Decoder{writer};

		EXPECT_TRUE(decoder.write(wrapMemory("66F", 3)).isError());
		EXPECT_EQ(0U, writer.viewWritten().size());
	}
}

TEST(TestBase16, decodingPartialMessage) {
	auto buffer = ByteBuffer<80>{};

	auto writer = ByteWriter{buffer};
	auto decoder = Base16Decoder{writer};

	// BASE16("fo") = "666F"
	EXPECT_TRUE(decoder.write(wrapMemory("66F", 4)).isError());
	EXPECT_EQ(wrapMemory("f", 1), writer.viewWritten());
}


TEST(TestBase16, decodingView) {
	auto plainText = StringLiteral{"546869732069732074657374206d6573736167652077652077616e7420746f20656e636f6465"};
	auto cipherText = wrapMemory("This is test message we want to encode", 38);

	uint32 j = 0;
	for (auto const i : base16Decode(plainText.view())) {
		auto frame = i.data();
		ASSERT_EQ(1U, frame.size());
		EXPECT_EQ(cipherText[j], frame[0]);
		j += 1;
	}

	EXPECT_EQ(cipherText.size(), j);
}


TEST(TestBase16, decodingViewOddNumber) {
	auto plainText = StringView{"54686"};

	uint32 j = 0;
	for (auto const i : base16Decode(plainText.view())) {
		(void)i;
		j += 1;
	}

	EXPECT_EQ(3U, j);
}


TEST(TestBase16, test_tryDecoding_InvalidInputLenght) {
    {
		auto const encodedText = wrapMemory("F", 1);
		auto maybeDecodingIterator = tryBase16Decode(encodedText);
		EXPECT_TRUE(maybeDecodingIterator.isError());
	}

    {
		auto const encodedText = wrapMemory("F65", 3);
		auto maybeDecodingIterator = tryBase16Decode(encodedText);
		EXPECT_TRUE(maybeDecodingIterator.isError());
	}
}

TEST(TestBase16, testDecodingIterator_InvalidData) {
	{
		auto const encodedText = wrapMemory("pX", 2);
		auto encodingHelper = base16Decode(encodedText);
		auto i = encodingHelper.begin();

		EXPECT_NE(encodingHelper.end(), i);
		auto frame = *i;
		EXPECT_EQ(0U, frame.size());
	}

	{
		auto const encodedText = wrapMemory("0AX1", 4);
		auto encodingHelper = base16Decode(encodedText);
		auto i = encodingHelper.begin();

		EXPECT_NE(encodingHelper.end(), i);

		{
			auto frame = *i;
			EXPECT_EQ(1U, frame.size());
			EXPECT_EQ(10U, frame[0]);
		}

		{
			++i;
			auto frame = *i;
			EXPECT_EQ(0U, frame.size());
		}
	}
}


TEST(TestBase16, decodingInvalidInputThrows) {
    byte buffer[30];
    auto writer = ByteWriter{wrapMemory(buffer)};
    auto encoder = Base16Decoder{writer};

	EXPECT_TRUE(encoder.write(wrapMemory("some! Not base16 (c)", 18)).isError());
}

TEST(TestBase16, decodingInputOfUnEvenSizeThrows) {
    byte buffer[30];
    auto dest = ByteWriter{wrapMemory(buffer)};
    auto encoder = Base16Decoder{dest};

	EXPECT_TRUE(encoder.write(wrapMemory("666F6F626172", 11)).isError());
	EXPECT_TRUE(encoder.write(wrapMemory("666F6F626172", 9)).isError());
}

TEST(TestBase16, decodingNonAsciiCharactersErrors) {
	byte const encoded[] = {0x66, 0xFF, 0x80, 0x36};
	auto buffer = ByteBuffer<4>{};
	auto writer = ByteWriter{buffer};

	EXPECT_TRUE(Base16Decoder{writer}.write(wrapMemory(encoded)).isError());
}

TEST(TestBase16, decodeByte) {
	EXPECT_EQ(0x00, *base16DecodeByte('0', '0'));
	EXPECT_EQ(0xAB, *base16DecodeByte('a', 'B'));
	EXPECT_EQ(0xFF, *base16DecodeByte('F', 'f'));
	EXPECT_TRUE(base16DecodeByte('g', '0').isError());
	EXPECT_TRUE(base16DecodeByte('0', 0xFF).isError());
}

TEST(TestBase16, roundTripAllByteValues) {
	byte data[256];
	for (int i = 0; i < 256; ++i) {
		data[i] = static_cast<byte>(i);
	}

	auto encoded = ByteBuffer<512>{};
	auto encodedWriter = ByteWriter{encoded};
	ASSERT_TRUE(Base16Encoder{encodedWriter}.write(wrapMemory(data)));

	auto decoded = ByteBuffer<256>{};
	auto decodedWriter = ByteWriter{decoded};
	ASSERT_TRUE(Base16Decoder{decodedWriter}.write(encoded.data()));
	EXPECT_EQ(wrapMemory(data), decoded.data());
}

TEST(TestBase16, decodingIntoSmallerBufferErrors) {
    byte buffer[3];
    auto writer = ByteWriter{wrapMemory(buffer)};
    auto encoder = Base16Decoder{writer};

	EXPECT_TRUE(encoder.write(wrapMemory("666F6F626172", 12)).isError());
}

TEST(TestBase16, virtualEncodedSizeAndTryDecodeValid) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};

	Base16Encoder encoder{writer};
	Encoder const& encBase = encoder;
	EXPECT_EQ(6U, encBase.encodedSize(wrapMemory("foo", 3)));

	Base16Decoder decoder{writer};
	Encoder const& decBase = decoder;
	EXPECT_EQ(3U, decBase.encodedSize(wrapMemory("666F6F", 6)));

	auto maybeDecoded = tryBase16Decode(wrapMemory("666F6F", 6));
	ASSERT_TRUE(maybeDecoded.isOk());
	uint32 count = 0;
	for (auto const frame : maybeDecoded.unwrap()) {
		EXPECT_EQ(1U, frame.size());
		++count;
	}
	EXPECT_EQ(3U, count);
}
