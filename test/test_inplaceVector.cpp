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
 *	@file		test/test_inplaceVector.cpp
 *	@brief		Test suite for Solace::InplaceVector
 ******************************************************************************/
#include <solace/inplaceVector.hpp>  // Class being tested.
#include <solace/dialstring.hpp>
#include <solace/string.hpp>

#include <gtest/gtest.h>
#include "mockTypes.hpp"
#include "typeDesign.hpp"

#include <type_traits>

using namespace Solace;

namespace {

struct PinnedType {
	int value;

	explicit PinnedType(int v) noexcept : value{v} {}
	PinnedType(PinnedType const&) = delete;
	PinnedType(PinnedType&&) = delete;
	PinnedType& operator= (PinnedType const&) = delete;
	PinnedType& operator= (PinnedType&&) = delete;
};

struct NonDefaultType {
	int value;

	explicit NonDefaultType(int v) noexcept : value{v} {}
	bool operator== (NonDefaultType const& rhs) const noexcept { return value == rhs.value; }
};

}  // namespace

static_assert(IsNothrowCopyable<InplaceVector<int32, 4>>, "Copyable value types make InplaceVector copyable");
static_assert(IsNothrowCopyable<InplaceVector<SimpleType, 4>>,
			  "Nothrow copyable T makes InplaceVector nothrow copyable");
static_assert(IsNothrowCopyable<InplaceVector<DialString, 8>>, "DialString InplaceVector is nothrow copyable");
static_assert(std::is_trivially_destructible_v<InplaceVector<int32, 4>>, "Trivial T keeps trivial destructor");
static_assert(std::is_trivially_destructible_v<InplaceVector<DialString, 8>>, "Trivial T keeps trivial destructor");
static_assert(!std::is_trivially_destructible_v<InplaceVector<SimpleType, 4>>, "Non-trivial T runs destructor");
static_assert(IsMoveOnly<InplaceVector<String, 4>>, "Move-only T makes InplaceVector move-only");
static_assert(!std::is_copy_constructible_v<InplaceVector<MoveOnlyType, 4>>, "Move-only T disables copy ctor");
static_assert(!std::is_copy_assignable_v<InplaceVector<MoveOnlyType, 4>>, "Move-only T disables copy assign");
static_assert(!std::is_copy_constructible_v<InplaceVector<PinnedType, 2>>, "Pinned T disables copy");
static_assert(!std::is_move_constructible_v<InplaceVector<PinnedType, 2>>, "Pinned T disables move");
static_assert(InplaceVector<int32, 8>::StaticCapacity == 8U);


TEST(TestInplaceVector, emptyAndZeroCapacity) {
	ASSERT_EQ(0, SimpleType::InstanceCount);
	{
		InplaceVector<SimpleType, 4> vec;
		EXPECT_TRUE(vec.empty());
		EXPECT_FALSE(vec.full());
		EXPECT_EQ(0U, vec.size());
		EXPECT_EQ(4U, vec.capacity());
		EXPECT_EQ(0, SimpleType::InstanceCount);
		EXPECT_EQ(vec.begin(), vec.end());
		EXPECT_TRUE(vec.view().empty());
		EXPECT_TRUE(vec.dataView().empty());
		EXPECT_THROW((void)vec[0], IndexOutOfRangeException);

		// pop_back and clear on an empty vector are safe no-ops
		vec.pop_back();
		vec.clear();
		EXPECT_TRUE(vec.empty());
	}
	EXPECT_EQ(0, SimpleType::InstanceCount);

	{
		InplaceVector<int32, 0> zero;
		auto const& cZero = zero;
		EXPECT_TRUE(cZero.empty());
		EXPECT_TRUE(cZero.full());
		EXPECT_EQ(0U, cZero.size());
		EXPECT_EQ(0U, cZero.capacity());
		EXPECT_EQ(nullptr, zero.data());
		EXPECT_EQ(nullptr, cZero.data());
		EXPECT_EQ(zero.begin(), zero.end());
		EXPECT_EQ(cZero.begin(), cZero.end());
		EXPECT_TRUE(cZero.view().empty());
		EXPECT_TRUE(cZero.dataView().empty());
		EXPECT_TRUE(zero.push_back(1).isError());
		EXPECT_TRUE(zero.emplace_back(2).isError());
		zero.pop_back();
		zero.clear();

		InplaceVector<int32, 0> copy{zero};
		InplaceVector<int32, 0> moved{mv(copy)};
		swap(zero, moved);
		EXPECT_EQ(zero, moved);
	}
}

TEST(TestInplaceVector, pushEmplaceOverflowPopAndClear) {
	ASSERT_EQ(0, SimpleType::InstanceCount);
	{
		InplaceVector<SimpleType, 3> vec;

		auto r0 = vec.emplace_back(1, 2, 3);
		ASSERT_TRUE(r0.isOk());
		EXPECT_EQ(SimpleType(1, 2, 3), r0.unwrap());

		SimpleType const s1{4, 5, 6};
		auto r1 = vec.push_back(s1);
		ASSERT_TRUE(r1.isOk());

		auto r2 = vec.push_back(SimpleType{7, 8, 9});
		ASSERT_TRUE(r2.isOk());

		EXPECT_TRUE(vec.full());
		EXPECT_FALSE(vec.empty());
		EXPECT_EQ(3U, vec.size());
		// 3 inside vec + 1 local s1
		EXPECT_EQ(4, SimpleType::InstanceCount);

		// Overflow must fail without constructing a new element
		EXPECT_TRUE(vec.emplace_back(10, 11, 12).isError());
		EXPECT_TRUE(vec.push_back(s1).isError());
		EXPECT_EQ(3U, vec.size());
		EXPECT_EQ(4, SimpleType::InstanceCount);

		EXPECT_EQ(SimpleType(1, 2, 3), vec[0]);
		EXPECT_EQ(SimpleType(4, 5, 6), vec[1]);
		EXPECT_EQ(SimpleType(7, 8, 9), vec[2]);
		EXPECT_THROW((void)vec[3], IndexOutOfRangeException);

		vec[1].x = 40;
		EXPECT_EQ(40, vec[1].x);

		vec.pop_back();
		EXPECT_EQ(2U, vec.size());
		EXPECT_FALSE(vec.full());
		EXPECT_EQ(3, SimpleType::InstanceCount);

		vec.clear();
		EXPECT_TRUE(vec.empty());
		EXPECT_EQ(0U, vec.size());
		EXPECT_EQ(1, SimpleType::InstanceCount);

		// Reusable after clear
		ASSERT_TRUE(vec.emplace_back(99, 98, 97).isOk());
		EXPECT_EQ(1U, vec.size());
		EXPECT_EQ(SimpleType(99, 98, 97), vec[0]);
	}
	EXPECT_EQ(0, SimpleType::InstanceCount);
}

TEST(TestInplaceVector, trivialTypePopAndClear) {
	InplaceVector<int32, 3> vec;
	ASSERT_TRUE(vec.push_back(10).isOk());
	ASSERT_TRUE(vec.push_back(20).isOk());
	EXPECT_EQ(2U, vec.size());

	vec.pop_back();
	EXPECT_EQ(1U, vec.size());
	EXPECT_EQ(10, vec[0]);

	vec.clear();
	EXPECT_TRUE(vec.empty());
	vec.pop_back();
	EXPECT_TRUE(vec.empty());
}

TEST(TestInplaceVector, nonDefaultAndPinnedTypes) {
	InplaceVector<NonDefaultType, 3> nonDefault;
	ASSERT_TRUE(nonDefault.emplace_back(5).isOk());
	ASSERT_TRUE(nonDefault.emplace_back(10).isOk());
	EXPECT_EQ(2U, nonDefault.size());
	EXPECT_EQ(5, nonDefault[0].value);
	EXPECT_EQ(10, nonDefault[1].value);

	InplaceVector<PinnedType, 2> pinned;
	ASSERT_TRUE(pinned.emplace_back(101).isOk());
	ASSERT_TRUE(pinned.emplace_back(202).isOk());
	EXPECT_TRUE(pinned.emplace_back(303).isError());
	EXPECT_EQ(101, pinned[0].value);
	EXPECT_EQ(202, pinned[1].value);
}

TEST(TestInplaceVector, copyConstructAndCopyAssign) {
	ASSERT_EQ(0, SimpleType::InstanceCount);
	{
		InplaceVector<SimpleType, 4> src;
		ASSERT_TRUE(src.emplace_back(1, 2, 3).isOk());
		ASSERT_TRUE(src.emplace_back(4, 5, 6).isOk());

		InplaceVector<SimpleType, 4> copy{src};
		EXPECT_EQ(src, copy);
		EXPECT_EQ(4, SimpleType::InstanceCount);

		copy[0].x = 100;
		EXPECT_EQ(1, src[0].x);
		EXPECT_NE(src, copy);

		// Copy assign smaller into larger
		InplaceVector<SimpleType, 4> bigger;
		ASSERT_TRUE(bigger.emplace_back(7, 8, 9).isOk());
		ASSERT_TRUE(bigger.emplace_back(10, 11, 12).isOk());
		ASSERT_TRUE(bigger.emplace_back(13, 14, 15).isOk());
		bigger = src;
		EXPECT_EQ(src, bigger);
		EXPECT_EQ(2U, bigger.size());

		// Self copy-assignment is a safe no-op
		auto& selfRef = bigger;
		bigger = selfRef;
		EXPECT_EQ(src, bigger);
	}
	EXPECT_EQ(0, SimpleType::InstanceCount);
}

TEST(TestInplaceVector, moveOnlyTypesAndSwapUnequalSizes) {
	ASSERT_EQ(0, MoveOnlyType::InstanceCount);
	{
		InplaceVector<MoveOnlyType, 4> a;
		ASSERT_TRUE(a.emplace_back(1).isOk());
		ASSERT_TRUE(a.push_back(MoveOnlyType{2}).isOk());
		ASSERT_TRUE(a.emplace_back(3).isOk());
		EXPECT_EQ(3, MoveOnlyType::InstanceCount);

		// Move construct empties source
		InplaceVector<MoveOnlyType, 4> b{mv(a)};
		EXPECT_TRUE(a.empty());
		EXPECT_EQ(3U, b.size());
		EXPECT_EQ(3, MoveOnlyType::InstanceCount);
		EXPECT_EQ(1, b[0].x_);
		EXPECT_EQ(2, b[1].x_);
		EXPECT_EQ(3, b[2].x_);

		// Swap when lhs.size() < rhs.size()
		ASSERT_TRUE(a.emplace_back(10).isOk());
		swap(a, b);
		EXPECT_EQ(3U, a.size());
		EXPECT_EQ(1U, b.size());
		EXPECT_EQ(10, b[0].x_);
		EXPECT_EQ(4, MoveOnlyType::InstanceCount);

		// Swap when lhs.size() > rhs.size()
		swap(a, b);
		EXPECT_EQ(1U, a.size());
		EXPECT_EQ(3U, b.size());
		EXPECT_EQ(10, a[0].x_);
		EXPECT_EQ(3, b[2].x_);

		// Self-swap is a safe no-op
		a.swap(a);
		EXPECT_EQ(1U, a.size());
		EXPECT_EQ(10, a[0].x_);

		// Move assignment replaces target and empties source
		a = mv(b);
		EXPECT_TRUE(b.empty());
		EXPECT_EQ(3U, a.size());
		EXPECT_EQ(3, MoveOnlyType::InstanceCount);

		// Self move-assignment is a safe no-op
		auto& selfRef = a;
		a = mv(selfRef);
		EXPECT_EQ(3U, a.size());
	}
	EXPECT_EQ(0, MoveOnlyType::InstanceCount);
}

TEST(TestInplaceVector, exceptionSafetyOnEmplaceCopyAndMove) {
	ASSERT_EQ(0, SometimesConstructable::InstanceCount);

	// Throwing inside emplace_back leaves size and existing elements intact
	SometimesConstructable::BlowUpEveryInstance = 3;
	{
		InplaceVector<SometimesConstructable, 4> vec;
		ASSERT_TRUE(vec.emplace_back(1).isOk());
		ASSERT_TRUE(vec.emplace_back(2).isOk());
		EXPECT_THROW((void)vec.emplace_back(3), Exception);
		EXPECT_EQ(2U, vec.size());
		EXPECT_EQ(2, SometimesConstructable::InstanceCount);
	}
	EXPECT_EQ(0, SometimesConstructable::InstanceCount);

	// Throwing mid-copy-construct destroys partially constructed elements
	SometimesConstructable::BlowUpEveryInstance = 5;
	{
		InplaceVector<SometimesConstructable, 4> src;
		ASSERT_TRUE(src.emplace_back(10).isOk());
		ASSERT_TRUE(src.emplace_back(20).isOk());
		ASSERT_TRUE(src.emplace_back(30).isOk());
		EXPECT_EQ(3, SometimesConstructable::InstanceCount);

		using Vec = InplaceVector<SometimesConstructable, 4>;
		EXPECT_THROW((void)Vec{src}, Exception);
		EXPECT_EQ(3, SometimesConstructable::InstanceCount);
	}
	EXPECT_EQ(0, SometimesConstructable::InstanceCount);

	// Throwing mid-copy-assign keeps target intact (strong guarantee)
	SometimesConstructable::BlowUpEveryInstance = 0;
	{
		InplaceVector<SometimesConstructable, 4> src;
		ASSERT_TRUE(src.emplace_back(10).isOk());
		ASSERT_TRUE(src.emplace_back(20).isOk());
		ASSERT_TRUE(src.emplace_back(30).isOk());

		InplaceVector<SometimesConstructable, 4> dst;
		ASSERT_TRUE(dst.emplace_back(99).isOk());
		EXPECT_EQ(4, SometimesConstructable::InstanceCount);

		// 5th total instance blows up on the 2nd element copied into tmp
		SometimesConstructable::BlowUpEveryInstance = 6;
		EXPECT_THROW(dst = src, Exception);
		EXPECT_EQ(1U, dst.size());
		EXPECT_EQ(99, dst[0].someValue);
		EXPECT_EQ(4, SometimesConstructable::InstanceCount);

		// Successful copy-assign and move-assign with throwing-capable type
		SometimesConstructable::BlowUpEveryInstance = 0;
		dst = src;
		EXPECT_EQ(3U, dst.size());
		EXPECT_EQ(30, dst[2].someValue);

		InplaceVector<SometimesConstructable, 4> moved{mv(dst)};
		EXPECT_TRUE(dst.empty());
		EXPECT_EQ(3U, moved.size());

		// Swap tail with throwing-capable type
		InplaceVector<SometimesConstructable, 4> small;
		ASSERT_TRUE(small.emplace_back(7).isOk());
		swap(small, moved);
		EXPECT_EQ(3U, small.size());
		EXPECT_EQ(1U, moved.size());
		EXPECT_EQ(7, moved[0].someValue);
	}
	EXPECT_EQ(0, SometimesConstructable::InstanceCount);
}

TEST(TestInplaceVector, viewsSlicesSearchEqualityAndIteration) {
	InplaceVector<int32, 5> vec;
	ASSERT_TRUE(vec.push_back(10).isOk());
	ASSERT_TRUE(vec.push_back(20).isOk());
	ASSERT_TRUE(vec.push_back(30).isOk());

	auto const& cvec = vec;
	EXPECT_EQ(3U * sizeof(int32), cvec.dataView().size());
	EXPECT_EQ(3U, cvec.view().size());
	EXPECT_TRUE(cvec.contains(20));
	EXPECT_FALSE(cvec.contains(99));

	auto const idx = cvec.indexOf(30);
	ASSERT_TRUE(idx.isSome());
	EXPECT_EQ(2U, idx.get());
	EXPECT_TRUE(cvec.indexOf(99).isNone());

	auto const expectedArr = std::initializer_list<int32>{10, 20, 30};
	auto const expectedView = arrayView(expectedArr.begin(), expectedArr.size());
	EXPECT_TRUE(vec == expectedView);
	EXPECT_TRUE(expectedView == vec);
	EXPECT_FALSE(vec != expectedView);
	EXPECT_FALSE(expectedView != vec);

	auto const midSlice = cvec.slice(1, 3);
	EXPECT_EQ(2U, midSlice.size());
	EXPECT_EQ(20, midSlice[0]);
	EXPECT_EQ(30, midSlice[1]);

	auto mutSlice = vec.slice(0, 2);
	mutSlice[0] = 11;
	EXPECT_EQ(11, vec[0]);
	EXPECT_TRUE(vec != expectedView);
	EXPECT_TRUE(expectedView != vec);

	int32 sum = 0;
	for (auto const& x : cvec) {
		sum += x;
	}
	EXPECT_EQ(61, sum);

	for (auto& x : vec) {
		x += 1;
	}
	EXPECT_EQ(12, vec[0]);
	EXPECT_EQ(21, vec[1]);
	EXPECT_EQ(31, vec[2]);
}

TEST(TestInplaceVector, valueStructReturnLikeApsiodConfig) {
	struct ConfigLike {
		InplaceVector<DialString, 2> endpoints;
	};

	auto buildConfig = []() -> Result<ConfigLike, Error> {
		ConfigLike cfg;
		auto ep1 = tryParseDialString("tcp:127.0.0.1:5640");
		if (!ep1) {
			return ep1.moveError();
		}
		if (auto res = cfg.endpoints.push_back(ep1.unwrap()); !res) {
			return res.moveError();
		}

		auto ep2 = tryParseDialString("unix:/run/apsiod/socket");
		if (!ep2) {
			return ep2.moveError();
		}
		if (auto res = cfg.endpoints.push_back(ep2.unwrap()); !res) {
			return res.moveError();
		}

		return Ok(mv(cfg));
	};

	auto maybeCfg = buildConfig();
	ASSERT_TRUE(maybeCfg.isOk());
	auto const& cfg = maybeCfg.unwrap();

	ASSERT_EQ(2U, cfg.endpoints.size());
	EXPECT_EQ(StringView{"127.0.0.1"}, cfg.endpoints[0].address);
	EXPECT_EQ(StringView{"5640"}, cfg.endpoints[0].service);
	EXPECT_EQ(StringView{"/run/apsiod/socket"}, cfg.endpoints[1].address);
}
