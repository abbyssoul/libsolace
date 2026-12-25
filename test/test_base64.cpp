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
 * @file: test/test_base64.cpp
 ********************************************************************************/
#include <solace/base64.hpp>  // Class being tested

#include <gtest/gtest.h>
#include <solace/exception.hpp>

#include <cstring>

using namespace Solace;


TEST(TestBase64, encodedSize) {
	EXPECT_EQ(0U, Base64Encoder::encodedSize(0));
	EXPECT_EQ(4U, Base64Encoder::encodedSize(1));
	EXPECT_EQ(4U, Base64Encoder::encodedSize(2));
	EXPECT_EQ(4U, Base64Encoder::encodedSize(3));
	EXPECT_EQ(8U, Base64Encoder::encodedSize(4));
	EXPECT_EQ(8U, Base64Encoder::encodedSize(5));
	EXPECT_EQ(8U, Base64Encoder::encodedSize(6));
}

TEST(TestBase64, decodedSize) {
	const char* nullStr = nullptr;
	EXPECT_EQ(0U, Base64Decoder::decodedSize(wrapMemory(nullStr, 0)));
	EXPECT_EQ(1U, Base64Decoder::decodedSize(wrapMemory("Zg==", 4)));
	EXPECT_EQ(2U, Base64Decoder::decodedSize(wrapMemory("Zm8=", 4)));
	EXPECT_EQ(3U, Base64Decoder::decodedSize(wrapMemory("Zm9v", 4)));
	EXPECT_EQ(4U, Base64Decoder::decodedSize(wrapMemory("Zm9vYg==", 8)));
	EXPECT_EQ(5U, Base64Decoder::decodedSize(wrapMemory("Zm9vYmE=", 8)));
	EXPECT_EQ(6U, Base64Decoder::decodedSize(wrapMemory("Zm9vYmFy", 8)));
}


TEST(TestBase64, encoderWrite) {
	auto	   buffer	 = ByteBuffer<64>{};
	auto const plainText = StringLiteral{"foobar"};

	//  BASE64("") = ""
	{
		auto sync	 = ByteWriter{buffer};
		auto encoder = Base64Encoder{sync};
		EXPECT_TRUE(encoder.write(plainText.substring(0, 0)).isOk());
		EXPECT_TRUE(sync.viewWritten().empty());
	}

	//  BASE64("f") = "Zg=="
	{
		auto sync	 = ByteWriter{buffer};
		auto encoder = Base64Encoder{sync};
		EXPECT_TRUE(encoder.write(plainText.substring(0, 1)).isOk());
		EXPECT_EQ(wrapMemory("Zg==", 4), sync.viewWritten());
	}

	//  BASE64("fo") = "Zm8="
	{
		auto sync	 = ByteWriter{buffer};
		auto encoder = Base64Encoder{sync};
		EXPECT_TRUE(encoder.write(plainText.substring(0, 2)).isOk());
		EXPECT_EQ(wrapMemory("Zm8=", 4), sync.viewWritten());
	}

	//  BASE64("foo") = "Zm9v"
	{
		auto sync	 = ByteWriter{buffer};
		auto encoder = Base64Encoder{sync};
		EXPECT_TRUE(encoder.write(plainText.substring(0, 3)).isOk());
		EXPECT_EQ(wrapMemory("Zm9v", 4), sync.viewWritten());
	}

	//  BASE64("foob") = "Zm9vYg=="
	{
		auto sync	 = ByteWriter{buffer};
		auto encoder = Base64Encoder{sync};
		EXPECT_TRUE(encoder.write(plainText.substring(0, 4)).isOk());
		EXPECT_EQ(wrapMemory("Zm9vYg==", 8), sync.viewWritten());
	}

	//  BASE64("fooba") = "Zm9vYmE="
	{
		auto sync	 = ByteWriter{buffer};
		auto encoder = Base64Encoder{sync};
		EXPECT_TRUE(encoder.write(plainText.substring(0, 5)).isOk());
		EXPECT_EQ(wrapMemory("Zm9vYmE=", 8), sync.viewWritten());
	}

	//  BASE64("foobar") = "Zm9vYmFy"
	{
		auto sync	 = ByteWriter{buffer};
		auto encoder = Base64Encoder{sync};
		EXPECT_TRUE(encoder.write(plainText.substring(0, 6)).isOk());
		EXPECT_EQ(wrapMemory("Zm9vYmFy", 8), sync.viewWritten());
	}


	{
		auto sync	 = ByteWriter{buffer};
		auto encoder = Base64Encoder{sync};
		EXPECT_TRUE(encoder.write(wrapMemory("This is test message we want to encode", 38)).isOk());
		EXPECT_EQ(wrapMemory("VGhpcyBpcyB0ZXN0IG1lc3NhZ2Ugd2Ugd2FudCB0byBlbmNvZGU=", 52), sync.viewWritten());
	}
}

TEST(TestBase64, decoderWrite) {
	auto buffer = ByteBuffer<64>{};

	{  //  BASE64("") = ""
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64Decoder{writer}.write(wrapMemory("", 0)));
		EXPECT_TRUE(writer.viewWritten().empty());
	}

	{  //  BASE64("f") = "Zg=="
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64Decoder{writer}.write(wrapMemory("Zg==", 4)));
		EXPECT_EQ(wrapMemory("f", 1), writer.viewWritten());
	}

	{  //  BASE64("fo") = "Zm8="
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64Decoder{writer}.write(wrapMemory("Zm8=", 4)));
		EXPECT_EQ(wrapMemory("fo", 2), writer.viewWritten());
	}

	{  //  BASE64("foo") = "Zm9v"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64Decoder{writer}.write(wrapMemory("Zm9v", 4)));
		EXPECT_EQ(wrapMemory("foo", 3), writer.viewWritten());
	}

	{  //  BASE64("foob") = "Zm9vYg=="
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64Decoder{writer}.write(wrapMemory("Zm9vYg==", 8)));
		EXPECT_EQ(wrapMemory("foob", 4), writer.viewWritten());
	}

	{  //  BASE64("fooba") = "Zm9vYmE="
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64Decoder{writer}.write(wrapMemory("Zm9vYmE=", 8)));
		EXPECT_EQ(wrapMemory("fooba", 5), writer.viewWritten());
	}

	{  //  BASE64("foobar") = "Zm9vYmFy"
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64Decoder{writer}.write(wrapMemory("Zm9vYmFy", 8)));
		EXPECT_EQ(wrapMemory("foobar", 6), writer.viewWritten());
	}

	{
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(
			Base64Decoder{writer}.write(wrapMemory("VGhpcyBpcyB0ZXN0IG1lc3NhZ2Ugd2Ugd2FudCB0byBlbmNvZGU=", 52)));
		EXPECT_EQ(wrapMemory("This is test message we want to encode", 38), writer.viewWritten());
	}
}


TEST(TestBase64, urlEncoderWrite) {
	auto buffer	 = ByteBuffer<70>{};
	auto writer	 = ByteWriter{buffer};
	auto encoder = Base64UrlEncoder{writer};

	EXPECT_TRUE(encoder.write(StringLiteral{"This is test message encoded as a URL safe base64"}));
	EXPECT_EQ(wrapMemory("VGhpcyBpcyB0ZXN0IG1lc3NhZ2UgZW5jb2RlZCBhcyBhIFVSTCBzYWZlIGJhc2U2NA==", 68),
			  writer.viewWritten());
}

TEST(TestBase64, urlDecoderWrite) {
	auto buffer	 = ByteBuffer<70>{};
	auto dest	 = ByteWriter{buffer};
	auto encoder = Base64UrlDecoder{dest};

	EXPECT_TRUE(encoder.write(StringLiteral{"VGhpcyBpcyB0ZXN0IG1lc3NhZ2UgZW5jb2RlZCBhcyBhIFVSTCBzYWZlIGJhc2U2NA=="}));
	EXPECT_EQ(wrapMemory("This is test message encoded as a URL safe base64", 49), dest.viewWritten());
}


TEST(TestBase64, encodingIterable) {
	auto const plainText  = wrapMemory("This is test message we want to encode", 38);
	auto const cipherText = wrapMemory("VGhpcyBpcyB0ZXN0IG1lc3NhZ2Ugd2Ugd2FudCB0byBlbmNvZGU=", 52);

	MemoryView::size_type j = 0;
	for (auto i : base64Encode(plainText)) {
		auto const chunk = i.data();
		EXPECT_EQ(cipherText.slice(j, j + chunk.size()), chunk);
		j += chunk.size();
	}

	EXPECT_EQ(cipherText.size(), j);
}


TEST(TestBase64, encodingUrlIterable) {
	auto const plainText  = wrapMemory("This is test message encoded as a URL safe base64", 49);
	auto const cipherText = wrapMemory("VGhpcyBpcyB0ZXN0IG1lc3NhZ2UgZW5jb2RlZCBhcyBhIFVSTCBzYWZlIGJhc2U2NA==", 68);

	MemoryView::size_type j = 0;
	for (auto i : base64UrlEncode(plainText)) {
		auto const chunk = i.data();
		EXPECT_EQ(cipherText.slice(j, j + chunk.size()), chunk);
		j += chunk.size();
	}

	EXPECT_EQ(cipherText.size(), j);
}


TEST(TestBase64, multilineMessageEncoding) {
	auto buffer = ByteBuffer<90>{};
	auto writer = ByteWriter{buffer};

	auto const plainText = StringLiteral{"This is line one\nThis is line two\nThis is line three\nAnd so on...\n"};
	auto const cipherText =
		StringLiteral{"VGhpcyBpcyBsaW5lIG9uZQpUaGlzIGlzIGxpbmUgdHdvClRoaXMgaXMgbGluZSB0aHJlZQpBbmQgc28gb24uLi4K"};

	EXPECT_TRUE(Base64Encoder{writer}.write(plainText));
	EXPECT_EQ(cipherText.view(), writer.viewWritten());
}


TEST(TestBase64, multilineMessageDecoding) {
	auto buffer = ByteBuffer<90>{};
	auto writer = ByteWriter{buffer};

	auto const plainText =
		StringLiteral{"VGhpcyBpcyBsaW5lIG9uZQpUaGlzIGlzIGxpbmUgdHdvClRoaXMgaXMgbGluZSB0aHJlZQpBbmQgc28gb24uLi4K"};
	auto const cipherText = StringLiteral{"This is line one\nThis is line two\nThis is line three\nAnd so on...\n"};

	EXPECT_TRUE(Base64Decoder{writer}.write(plainText));
	EXPECT_EQ(cipherText.view(), writer.viewWritten());
}

TEST(TestBase64, unicodeCharactersEncoding) {
	auto buffer = ByteBuffer<30>{};
	auto writer = ByteWriter{buffer};

	auto const plainText  = StringLiteral{"foo © bar 𝌆 baz"};
	auto const cipherText = StringLiteral{"Zm9vIMKpIGJhciDwnYyGIGJheg=="};

	EXPECT_TRUE(Base64Encoder{writer}.write(plainText));
	EXPECT_EQ(cipherText.view(), writer.viewWritten());
}

TEST(TestBase64, unicodeCharactersDecoding) {
	auto buffer = ByteBuffer<30>{};
	auto writer = ByteWriter{buffer};

	auto const plainText  = StringLiteral{"Zm9vIMKpIGJhciDwnYyGIGJheg=="};
	auto const cipherText = StringLiteral{"foo © bar 𝌆 baz"};

	EXPECT_TRUE(Base64Decoder{writer}.write(plainText));
	EXPECT_EQ(cipherText.view(), writer.viewWritten());
}


TEST(TestBase64, decodingIterable) {
	auto const plainText  = wrapMemory("VGhpcyBpcyB0ZXN0IG1lc3NhZ2Ugd2Ugd2FudCB0byBlbmNvZGU=", 52);
	auto const cipherText = wrapMemory("This is test message we want to encode", 38);

	MemoryView::size_type j = 0;
	for (auto i : base64Decode(plainText)) {
		auto const chunk = i.data();
		EXPECT_EQ(cipherText.slice(j, j + chunk.size()), chunk);
		j += chunk.size();
	}

	EXPECT_EQ(cipherText.size(), j);
}


TEST(TestBase64, decodingUrlIterable) {
	auto const plainText  = wrapMemory("VGhpcyBpcyB0ZXN0IG1lc3NhZ2UgZW5jb2RlZCBhcyBhIFVSTCBzYWZlIGJhc2U2NA==", 68);
	auto const cipherText = wrapMemory("This is test message encoded as a URL safe base64", 49);

	MemoryView::size_type j = 0;
	for (auto i : base64UrlDecode(plainText)) {
		auto const chunk = i.data();
		EXPECT_EQ(cipherText.slice(j, j + chunk.size()), chunk);
		j += chunk.size();
	}

	EXPECT_EQ(cipherText.size(), j);
}


TEST(TestBase64, decodingInputOfInvalidSizeErrors) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};
	auto decoder = Base64Decoder{writer};

	EXPECT_TRUE(decoder.write(StringLiteral{"Zg="}.view()).isError());
	EXPECT_TRUE(decoder.write(StringLiteral{"Zm9vY"}.view()).isError());
	EXPECT_TRUE(writer.viewWritten().empty());
}


TEST(TestBase64, decodingInvalidPaddingErrors) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};
	auto decoder = Base64Decoder{writer};

	EXPECT_TRUE(decoder.write(StringLiteral{"Z==="}.view()).isError());
	EXPECT_TRUE(decoder.write(StringLiteral{"===="}.view()).isError());
	EXPECT_TRUE(decoder.write(StringLiteral{"Z=g="}.view()).isError());  // Padding in the middle
	EXPECT_TRUE(decoder.write(StringLiteral{"Zg==Zg=="}.view()).isError());  // Padding before the end
}


TEST(TestBase64, decodingInvalidCharacterErrors) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};

	EXPECT_TRUE(Base64Decoder{writer}.write(StringLiteral{"Zm9!"}.view()).isError());
	// URL-safe characters are not valid in the standard alphabet, and vice versa
	EXPECT_TRUE(Base64Decoder{writer}.write(StringLiteral{"ab-_"}.view()).isError());
	EXPECT_TRUE(Base64UrlDecoder{writer}.write(StringLiteral{"ab+/"}.view()).isError());
}


TEST(TestBase64, decodingPartialMessage) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};

	// First block is valid, second is not: the first block is still written
	EXPECT_TRUE(Base64Decoder{writer}.write(StringLiteral{"Zm9v!m9v"}.view()).isError());
	EXPECT_EQ(wrapMemory("foo", 3), writer.viewWritten());
}

TEST(TestBase64, virtualEncodedSize) {
	auto buffer = ByteBuffer<16>{};
	auto writer = ByteWriter{buffer};

	Base64Encoder encoder{writer};
	Encoder const& encBase = encoder;
	EXPECT_EQ(4U, encBase.encodedSize(wrapMemory("foo", 3)));

	Base64Decoder decoder{writer};
	Encoder const& decBase = decoder;
	EXPECT_EQ(3U, decBase.encodedSize(StringLiteral{"Zm9v"}.view()));
}


TEST(TestBase64, decodingIntoSmallerBufferErrors) {
	auto buffer = ByteBuffer<2>{};
	auto writer = ByteWriter{buffer};

	EXPECT_TRUE(Base64Decoder{writer}.write(StringLiteral{"Zm9v"}.view()).isError());
}


TEST(TestBase64, urlAlphabetDiffersFromStandard) {
	byte const data[] = {0xFB, 0xFF, 0xBF};

	auto buffer = ByteBuffer<8>{};
	{
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64Encoder{writer}.write(wrapMemory(data)));
		EXPECT_EQ(wrapMemory("+/+/", 4), buffer.data());
	}
	{
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64UrlEncoder{writer}.write(wrapMemory(data)));
		EXPECT_EQ(wrapMemory("-_-_", 4), buffer.data());
	}
	{
		auto writer = ByteWriter{buffer};
		EXPECT_TRUE(Base64UrlDecoder{writer}.write(wrapMemory("-_-_", 4)));
		EXPECT_EQ(wrapMemory(data), buffer.data());
	}
}


TEST(TestBase64, decodingIteratorInvalidBlockIsEmpty) {
	auto const encodedText = StringLiteral{"Zm9v!m9vZm"};

	auto decoded = base64Decode(encodedText.view());
	auto i = decoded.begin();
	EXPECT_EQ(3U, (*i).size());

	++i;  // Invalid character
	EXPECT_TRUE((*i).empty());

	++i;  // Incomplete block
	EXPECT_NE(decoded.end(), i);
	EXPECT_TRUE((*i).empty());

	++i;
	EXPECT_EQ(decoded.end(), i);
}


TEST(TestBase64, roundTripAllByteValues) {
	byte data[256];
	for (int i = 0; i < 256; ++i) {
		data[i] = static_cast<byte>(i);
	}

	auto encoded = ByteBuffer<344>{};
	auto encodedWriter = ByteWriter{encoded};
	ASSERT_TRUE(Base64Encoder{encodedWriter}.write(wrapMemory(data)));
	EXPECT_EQ(Base64Encoder::encodedSize(256), encoded.size());

	auto decoded = ByteBuffer<256>{};
	auto decodedWriter = ByteWriter{decoded};
	ASSERT_TRUE(Base64Decoder{decodedWriter}.write(encoded.data()));
	EXPECT_EQ(wrapMemory(data), decoded.data());
}
