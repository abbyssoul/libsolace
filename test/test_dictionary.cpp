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
 *	@file test/test_dictionary.cpp
 *	@brief		Test suit for Solace::Dictionary
 ******************************************************************************/
#include <solace/dictionary.hpp>    // Class being tested.

#include <gtest/gtest.h>
#include "typeDesign.hpp"
#include "mockTypes.hpp"

using namespace Solace;

static_assert(IsMoveOnly<Dictionary<int32, int32>>, "Dictionary owns its storage");


TEST(TestDictionary, testEmptyIntegralDictionaryIsEmpty) {
    Dictionary<int32, int32> v;

    EXPECT_TRUE(v.empty());
	EXPECT_EQ(0U, v.size());
	EXPECT_EQ(0U, v.capacity());
}


TEST(TestDictionary, testEmptyDictionaryIsEmpty) {
    // Test pre-condition
    ASSERT_EQ(0, SimpleType::InstanceCount);

    Dictionary<int32, SimpleType> v;

    EXPECT_TRUE(v.empty());
	EXPECT_EQ(0U, v.size());
	EXPECT_EQ(0U, v.capacity());
	EXPECT_EQ(0, SimpleType::InstanceCount);
}

TEST(TestDictionary, factoryIntergralWithCapacity) {
	auto maybeDict = makeDictionary<int32, int32>(10);
	ASSERT_TRUE(maybeDict.isOk());
	auto& v = maybeDict.unwrap();

	EXPECT_EQ(10U, v.capacity());
    EXPECT_TRUE(v.empty());
	EXPECT_EQ(0U, v.size());
}

TEST(TestDictionary, factoryWithCapacityCreatesNoObjects) {
    ASSERT_EQ(0, SimpleType::InstanceCount);
	auto maybeDict = makeDictionary<int32, SimpleType>(10);
	ASSERT_TRUE(maybeDict.isOk());
	auto& v = maybeDict.unwrap();

	EXPECT_EQ(10U, v.capacity());
    EXPECT_TRUE(v.empty());
	EXPECT_EQ(0U, v.size());
    EXPECT_EQ(0, SimpleType::InstanceCount);
}


TEST(TestDictionary, addIntoEmptyCollectionFails) {
    Dictionary<int32, int32> integral;
	EXPECT_TRUE(integral.put(212, 8288).isError());

    Dictionary<int32, SimpleType> custom;
	EXPECT_TRUE(custom.put(212, {1, 2, 3}).isError());
	EXPECT_EQ(0, SimpleType::InstanceCount);
}


TEST(TestDictionary, addIntoIntegralNonEmptyCollection) {
	auto maybeDict = makeDictionary<int32, int32>(10);
	ASSERT_TRUE(maybeDict.isOk());
	auto& v = maybeDict.unwrap();

	EXPECT_EQ(10U, v.capacity());
    EXPECT_TRUE(v.empty());

    v.put(321, 99888);
    EXPECT_FALSE(v.empty());
	EXPECT_EQ(1U, v.size());

    v.put(132, 99888);
    EXPECT_FALSE(v.empty());
	EXPECT_EQ(2U, v.size());
}

TEST(TestDictionary, addIntoNonEmptyCollection) {
    ASSERT_EQ(0, SimpleType::InstanceCount);
    {
		auto maybeDict = makeDictionary<int32, SimpleType>(10);
		ASSERT_TRUE(maybeDict.isOk());
		auto& v = maybeDict.unwrap();

		EXPECT_EQ(10U, v.capacity());
        EXPECT_TRUE(v.empty());

        v.put(321, 99888, 2, 3);
        EXPECT_FALSE(v.empty());
		EXPECT_EQ(1U, v.size());

        v.put(132, 99888, 3, 2);
        EXPECT_FALSE(v.empty());
		EXPECT_EQ(2U, v.size());
    }

    ASSERT_EQ(0, SimpleType::InstanceCount);
}


TEST(TestDictionary, containsDataType) {
    ASSERT_EQ(0, SimpleType::InstanceCount);
    {
		auto maybeDict = makeDictionary<int32, SimpleType>(3);
		ASSERT_TRUE(maybeDict.isOk());
		auto& dict = *maybeDict;

		dict.put(0, {99888, 2, 3});
		dict.put(321, {1, 2, 3});
		dict.put(17, {3, 0, 0});

		EXPECT_TRUE(dict.contains(321));
		EXPECT_TRUE(dict.contains(17));
		EXPECT_FALSE(dict.contains(18));
    }

    ASSERT_EQ(0, SimpleType::InstanceCount);
}


TEST(TestDictionary, containsUsingCustomKey) {
    ASSERT_EQ(0, SimpleType::InstanceCount);
    {
		auto maybeDict = makeDictionary<int32, SimpleType>(3);
		ASSERT_TRUE(maybeDict.isOk());
		auto& dict = *maybeDict;

		dict.put(0, {99888, 2, 3});
		dict.put(321, {1, 2, 3});
		dict.put(17, {3, 0, 0});

		EXPECT_TRUE(dict.contains(321));
		EXPECT_TRUE(dict.contains(17));
		EXPECT_FALSE(dict.contains(18));
    }

    ASSERT_EQ(0, SimpleType::InstanceCount);
}


TEST(TestDictionary, forEachValue) {
    ASSERT_EQ(0, SimpleType::InstanceCount);
    {
		auto maybeDict = makeDictionary<int32, SimpleType>(3);
		ASSERT_TRUE(maybeDict.isOk());
		auto& dict = *maybeDict;

		dict.put(-1,  {1, 2, 3});
		dict.put(13, {2, 3, 4});
		dict.put(17, {3, 4, 5});

        int32 acc = 0;
        int32 counter = 1;
		for (auto const& i : dict.values()) {
            EXPECT_EQ(counter, i.x);
            acc += i.z;
            counter += 1;
        }

        EXPECT_EQ(12, acc);

        acc = 0;
		for (auto const& i : dict.keys()) {
            acc += i;
        }

        EXPECT_EQ(29, acc);
    }

    ASSERT_EQ(0, SimpleType::InstanceCount);
}


TEST(TestDictionary, iterateForeach) {
	ASSERT_EQ(0, SimpleType::InstanceCount);
	{
		auto maybeDict = makeDictionary<int32, SimpleType>(3);
		ASSERT_TRUE(maybeDict.isOk());
		auto& dict = *maybeDict;
		dict.put(-1,  {1, 2, 3});
		dict.put(13, {2, 3, 4});
		dict.put(17, {3, 4, 5});

		ASSERT_EQ(3, SimpleType::InstanceCount);

		int32 index = 0;
		int32 expectedKeys[] = {-1, 13, 17};
		int32 expectedChecks[][3] = {{1, 2, 3}, {2, 3, 4}, {3, 4, 5}};
		for (auto entry : dict) {
			EXPECT_EQ(expectedKeys[index], entry.key);
			EXPECT_EQ(expectedChecks[index][0], entry.value.x);
			EXPECT_EQ(expectedChecks[index][1], entry.value.y);
			EXPECT_EQ(expectedChecks[index][2], entry.value.z);
			index += 1;

			// Make sure iterator does not create copies
			EXPECT_EQ(3, SimpleType::InstanceCount);
		}

		EXPECT_EQ(3, SimpleType::InstanceCount);
	}

	ASSERT_EQ(0, SimpleType::InstanceCount);
}


TEST(TestDictionary, constructionThrow) {
    ASSERT_EQ(0, SimpleType::InstanceCount);
    ASSERT_EQ(0, SometimesConstructable::InstanceCount);

	SometimesConstructable::BlowUpEveryInstance = 2;
    {
		auto maybeDict = makeDictionary<SimpleType, SometimesConstructable>(3);
		ASSERT_TRUE(maybeDict.isOk());
		auto& dict = *maybeDict;

		EXPECT_TRUE(dict.put({81, 2, 3}, 1).isOk());
		EXPECT_ANY_THROW(dict.put({12, 7, 3}, 2).isOk());

		EXPECT_EQ(1, SimpleType::InstanceCount);
		EXPECT_EQ(1, SometimesConstructable::InstanceCount);
    }
	EXPECT_EQ(0, SometimesConstructable::InstanceCount);
}


TEST(TestDictionary, find) {
	ASSERT_EQ(0, SimpleType::InstanceCount);
	{
		auto maybeDict = makeDictionary<int32, SimpleType>(3);
		ASSERT_TRUE(maybeDict.isOk());
		auto& dict = *maybeDict;
		dict.put(-1,  {1, 2, 3});
		dict.put(13, {2, 3, 4});
		dict.put(17, {3, 4, 5});

		ASSERT_EQ(3, SimpleType::InstanceCount);

		EXPECT_TRUE(dict.find(32).isNone());

		auto maybeValueRef = dict.find(13);
		EXPECT_TRUE(maybeValueRef.isSome());
		auto& value = *maybeValueRef;
		EXPECT_EQ(3, SimpleType::InstanceCount);

		EXPECT_EQ(2, value.x);
		EXPECT_EQ(3, value.y);
		EXPECT_EQ(4, value.z);
	}

	ASSERT_EQ(0, SimpleType::InstanceCount);
}

TEST(TestDictionary, rejectsMisalignedStorageBeforeTakingEitherResource) {
	alignas(uint32) byte data[2 * sizeof(uint32) + 1]{};
	auto				 keys	= MemoryResource{wrapMemory(data, sizeof(uint32))};
	auto				 values = MemoryResource{wrapMemory(data + sizeof(uint32) + 1, sizeof(uint32))};
	EXPECT_FALSE((makeDictionary<uint32, uint32>(mv(keys), mv(values))));
	EXPECT_EQ(sizeof(uint32), keys.size());
	EXPECT_EQ(sizeof(uint32), values.size());
}

TEST(TestDictionary, putOverflowAndRollbackKeepsKeysAndValuesInSync) {
	ASSERT_EQ(0, SimpleType::InstanceCount);
	{
		// Valid MemoryResource-backed dictionary where key capacity (1) < value capacity (2)
		alignas(uint32) byte	 keysBuf[sizeof(uint32)]{};
		alignas(SimpleType) byte valuesBuf[2 * sizeof(SimpleType)]{};

		auto maybeDict = makeDictionary<uint32, SimpleType>(MemoryResource{wrapMemory(keysBuf)},
															MemoryResource{wrapMemory(valuesBuf)});
		ASSERT_TRUE(maybeDict.isOk());
		auto& dict = maybeDict.unwrap();

		ASSERT_TRUE(dict.put(1U, SimpleType{1, 2, 3}).isOk());
		EXPECT_EQ(1U, dict.size());
		EXPECT_EQ(1, SimpleType::InstanceCount);

		// Rvalue put: value fits, key overflows -> value must be popped back
		EXPECT_TRUE(dict.put(2U, SimpleType{4, 5, 6}).isError());
		EXPECT_EQ(1U, dict.size());
		EXPECT_EQ(1U, dict.keys().size());
		EXPECT_EQ(1U, dict.values().size());
		EXPECT_EQ(1, SimpleType::InstanceCount);

		// Variadic emplace put: value fits, key overflows -> value must be popped back
		EXPECT_TRUE(dict.put(3U, 7, 8, 9).isError());
		EXPECT_EQ(1U, dict.size());
		EXPECT_EQ(1U, dict.keys().size());
		EXPECT_EQ(1U, dict.values().size());
		EXPECT_EQ(1, SimpleType::InstanceCount);
	}
	EXPECT_EQ(0, SimpleType::InstanceCount);

	{
		// Variadic put when values storage itself is full
		auto maybeDict = makeDictionary<int32, SimpleType>(1);
		ASSERT_TRUE(maybeDict.isOk());
		auto& dict = maybeDict.unwrap();

		ASSERT_TRUE(dict.put(1, 10, 20, 30).isOk());
		EXPECT_TRUE(dict.put(2, 40, 50, 60).isError());
		EXPECT_EQ(1U, dict.size());
		EXPECT_EQ(1, SimpleType::InstanceCount);
	}
	EXPECT_EQ(0, SimpleType::InstanceCount);
}
