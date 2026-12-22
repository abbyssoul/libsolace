/*
*  Copyright 2018 Ivan Ryabov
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
 * dialstring Unit Test Suit
 *	@file test/test_dialstring.cpp
 *	@brief		Test suit for styxe::DialString
 ******************************************************************************/
#include <solace/dialstring.hpp>    // Class being tested.

#include <solace/output_utils.hpp>

#include "typeDesign.hpp"
#include <gtest/gtest.h>
#include <sstream>

using namespace Solace;

static_assert(std::is_trivially_copyable_v<DialString>, "DialString is a view into the parsed string");

TEST(TestDialString, parsingEmptyStringIsNotOk) {
	auto res = tryParseDialString("");
	ASSERT_TRUE(res.isError());
}


TEST(TestDialString, parsingAddressOnlyDefaultsProtocolToUnknown) {
    auto res = tryParseDialString("filename");
	ASSERT_TRUE(res.isOk());
	EXPECT_EQ(kProtocolNone, res.unwrap().protocol);
	EXPECT_EQ("filename", res.unwrap().address);
	EXPECT_TRUE(res.unwrap().service.empty());
}


TEST(TestDialString, parsingServiceOnlyIsOk) {
	auto res = tryParseDialString("::http");
	ASSERT_TRUE(res.isOk());
	EXPECT_EQ(kProtocolNone, res.unwrap().protocol);
	EXPECT_EQ("", res.unwrap().address);
	EXPECT_EQ("http", res.unwrap().service);
}


TEST(TestDialString, parsingAddressAndProtocolIsOk) {
    auto res = tryParseDialString("sctp:10.3.2.1");
    ASSERT_TRUE(res.isOk());
	EXPECT_EQ(kProtocolSCTP, res.unwrap().protocol);
    EXPECT_EQ("10.3.2.1", res.unwrap().address);
    EXPECT_TRUE(res.unwrap().service.empty());
}

TEST(TestDialString, parsingFullValueIsOk) {
    auto res = tryParseDialString("udp:10.3.2.1:54321");
    ASSERT_TRUE(res.isOk());
	EXPECT_EQ(kProtocolUDP, res.unwrap().protocol);
    EXPECT_EQ("10.3.2.1", res.unwrap().address);
    EXPECT_EQ("54321", res.unwrap().service);
}

TEST(TestDialString, parsingUnixPathIsOk) {
    auto res = tryParseDialString("unix:/dev/null");
    ASSERT_TRUE(res.isOk());
	EXPECT_EQ(kProtocolUnix, res.unwrap().protocol);
    EXPECT_EQ("/dev/null", res.unwrap().address);
    EXPECT_TRUE(res.unwrap().service.empty());
}

TEST(TestDialString, parsingProtocolOnly) {
    auto res = tryParseDialString("blah:");
    ASSERT_TRUE(res.isOk());
	EXPECT_EQ(atom("blah"), res.unwrap().protocol);
    EXPECT_EQ("", res.unwrap().address);
    EXPECT_TRUE(res.unwrap().service.empty());
}

TEST(TestDialString, parsingNonNullTerminatedProtocolOnly) {
	char const raw[] = {'s', '\x0c', 'n', 'e', 'p', ':'};
	auto const res = tryParseDialString(StringView{raw, sizeof(raw)});
	ASSERT_TRUE(res.isOk());
	EXPECT_EQ(atom("s\x0cnep"), res.unwrap().protocol);
	EXPECT_TRUE(res.unwrap().address.empty());
	EXPECT_TRUE(res.unwrap().service.empty());
}

TEST(TestDialString, parsingNonAtomProtocolIsError) {
	auto res = tryParseDialString("somelongvalue:87212");
	ASSERT_TRUE(res.isError());
}

TEST(TestDialString, rejectsExtraFieldsAndMalformedBrackets) {
	for (auto const* input : {"tcp:host:80:extra", "tcp:host:80:", "tcp:::1:80", "tcp:[::1", "tcp:[]:80",
							  "tcp:[::1]tail:80", "tcp:host]:80"}) {
		EXPECT_FALSE(tryParseDialString(input)) << input;
	}
}

TEST(TestDialString, preservesEmbeddedColons) {
	auto const tcp = tryParseDialString("tcp:[2001:db8::1]:443");
	ASSERT_TRUE(tcp);
	EXPECT_EQ("2001:db8::1", (*tcp).address);
	EXPECT_EQ("443", (*tcp).service);
	auto const local = tryParseDialString("unix:/tmp/dir:socket");
	ASSERT_TRUE(local);
	EXPECT_EQ("/tmp/dir:socket", (*local).address);
	EXPECT_TRUE((*local).service.empty());
}

TEST(TestDialString, streamedAddressesRoundTripWithoutChangingTheService) {
	for (auto const* text : {"tcp:[::1]:5640", "tcp:[::]:5640", "udp:[2001:db8::a]", "tcp:[fe80::1%eth0]:http",
							 "tcp:[::ffff:192.0.2.1]:443", "tcp:192.0.2.1:80", "tcp:host:http", "unix:/tmp/a:b"}) {
		SCOPED_TRACE(text);
		auto const original = tryParseDialString(text);
		ASSERT_TRUE(original);
		auto stream = std::ostringstream{};
		stream << *original;
		auto const formatted = stream.str();
		EXPECT_EQ(text, formatted);
		auto const parsed = tryParseDialString(formatted.c_str());
		ASSERT_TRUE(parsed);
		EXPECT_EQ((*original).protocol, (*parsed).protocol);
		EXPECT_EQ((*original).address, (*parsed).address);
		EXPECT_EQ((*original).service, (*parsed).service);
	}
}
