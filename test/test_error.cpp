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
 *	@file test/test_error.cpp
 *	@brief		Test suit for Solace::Error
 ******************************************************************************/
#include <solace/error.hpp>    // Class being tested.
#include <solace/errorDomain.hpp>
#include <solace/posixErrorDomain.hpp>
#include <solace/string.hpp>

#include <gtest/gtest.h>
#include "typeDesign.hpp"
#include "mockTypes.hpp"

#include <cerrno>
#include <cstring>

using namespace Solace;

static_assert(std::is_trivially_copyable_v<Error>, "Error is a cheap value to return");
static_assert(!std::is_default_constructible_v<Error>, "Error always has a code and a domain");

namespace {

struct CustomErrorDomain final : public ErrorDomain {
	StringView name() const noexcept override {
		return StringLiteral{"CustomTestDomain"};
	}

	String message(int code) const noexcept override {
		return (code == 7)
				? makeString(StringLiteral{"lucky seven"})
				: makeString(StringLiteral{"custom error"});
	}
};

}  // namespace


TEST(TestError, constructor) {
	auto const testCategory = atom("test");
	Error const v{testCategory, 1, "Test"};

	EXPECT_TRUE(static_cast<bool>(v));
	EXPECT_EQ(testCategory, v.domain());
	EXPECT_EQ(1, v.value());
	EXPECT_EQ(StringLiteral("Test"), v.tag());
}

TEST(TestError, constructorWithoutTagAndBoolConversion) {
	auto const testCategory = atom("test");
	Error const zeroErr{testCategory, 0};
	Error const nonZeroErr{testCategory, 5};

	EXPECT_FALSE(static_cast<bool>(zeroErr));
	EXPECT_TRUE(zeroErr.tag().empty());
	EXPECT_EQ(testCategory, zeroErr.domain());
	EXPECT_EQ(0, zeroErr.value());

	EXPECT_TRUE(static_cast<bool>(nonZeroErr));
	EXPECT_TRUE(nonZeroErr.tag().empty());
	EXPECT_EQ(5, nonZeroErr.value());
}

TEST(TestError, equalityAndSwap) {
	auto const catA = atom("catA");
	auto const catB = atom("catB");

	Error a{catA, 1, "tagA"};
	Error const aSame{catA, 1, "otherTag"};
	Error b{catB, 2, "tagB"};
	Error const aDiffCode{catA, 2, "tagA"};

	EXPECT_TRUE(a == aSame);
	EXPECT_FALSE(a == b);
	EXPECT_FALSE(a == aDiffCode);

	swap(a, b);
	EXPECT_EQ(catB, a.domain());
	EXPECT_EQ(2, a.value());
	EXPECT_EQ(StringLiteral("tagB"), a.tag());
	EXPECT_EQ(catA, b.domain());
	EXPECT_EQ(1, b.value());
	EXPECT_EQ(StringLiteral("tagA"), b.tag());
}

TEST(TestError, toStringKnownAndUnknownDomain) {
	auto const sysErr = makeSystemError(ENOENT, "open");
	EXPECT_EQ(StringView{std::strerror(ENOENT)}, sysErr.toString().view());

	auto const unknownCategory = atom("unkn");
	Error const unknownErr{unknownCategory, 42, "missing"};
	EXPECT_EQ(StringView{"unkn: missing"}, unknownErr.toString().view());
}

TEST(TestError, systemErrorDomainAndFactories) {
	auto const maybeDomain = findErrorDomain(SystemCategory);
	ASSERT_TRUE(maybeDomain.isSome());
	EXPECT_EQ(StringView{"PosixSystemError"}, maybeDomain.get().name());
	EXPECT_EQ(StringView{std::strerror(EINVAL)}, maybeDomain.get().message(EINVAL).view());

	EXPECT_TRUE(findErrorDomain(atom("nope")).isNone());

	auto const sysNoTag = makeSystemError(EACCES);
	EXPECT_EQ(SystemCategory, sysNoTag.domain());
	EXPECT_EQ(EACCES, sysNoTag.value());
	EXPECT_TRUE(sysNoTag.tag().empty());

	errno = EBUSY;
	auto const fromErrno = makeErrno();
	EXPECT_EQ(SystemCategory, fromErrno.domain());
	EXPECT_EQ(EBUSY, fromErrno.value());
	EXPECT_TRUE(fromErrno.tag().empty());

	errno = EEXIST;
	auto const fromErrnoTagged = makeErrno("create");
	EXPECT_EQ(SystemCategory, fromErrnoTagged.domain());
	EXPECT_EQ(EEXIST, fromErrnoTagged.value());
	EXPECT_EQ(StringLiteral("create"), fromErrnoTagged.tag());

	auto const basic = makeError(BasicError::InvalidInput, "parse");
	EXPECT_EQ(SystemCategory, basic.domain());
	EXPECT_EQ(static_cast<int>(BasicError::InvalidInput), basic.value());

	auto const generic = makeError(GenericError::NOMEM, "alloc");
	EXPECT_EQ(SystemCategory, generic.domain());
	EXPECT_EQ(static_cast<int>(GenericError::NOMEM), generic.value());

	auto const systemErr = makeError(SystemErrors::Overflow, "write");
	EXPECT_EQ(SystemCategory, systemErr.domain());
	EXPECT_EQ(static_cast<int>(SystemErrors::Overflow), systemErr.value());
}

TEST(TestError, registerErrorDomain) {
	static CustomErrorDomain customDomain;
	static CustomErrorDomain conflictingDomain;
	auto const category = atom("cust");

	auto const id = registerErrorDomain(category, customDomain);
	EXPECT_GT(id, 0U);
	// Re-registering the same domain instance is idempotent
	EXPECT_EQ(id, registerErrorDomain(category, customDomain));
	// Registering a different domain under an existing category fails
	EXPECT_EQ(0U, registerErrorDomain(category, conflictingDomain));

	auto const maybeFound = findErrorDomain(category);
	ASSERT_TRUE(maybeFound.isSome());
	EXPECT_EQ(StringView{"CustomTestDomain"}, maybeFound.get().name());

	Error const err{category, 7, "tag"};
	EXPECT_EQ(StringView{"lucky seven"}, err.toString().view());
}
