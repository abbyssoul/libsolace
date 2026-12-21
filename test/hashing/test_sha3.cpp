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
 * @file: test/hashing/test_sha3.cpp
 * Expected digests are the FIPS 202 SHA3-256 examples, and hashlib.sha3_256 for the block boundary cases.
*******************************************************************************/
#include <solace/hashing/sha3.hpp>  // Class being tested
#include <solace/output_utils.hpp>

#include <gtest/gtest.h>

#include <type_traits>

using namespace Solace;
using namespace Solace::hashing;


namespace {

/// Hash the given string in one go and return the hex-encoded digest.
template <typename Hash = Sha3>
String
hexDigest(StringView message, Hash hash = Hash{}) {
	hash.update(message.view());

	return hash.digest().toString();
}


/// Hash count copies of the given character.
template <typename Hash = Sha3>
String
hexDigestOfRepeated(char c, MemoryView::size_type count, Hash hash = Hash{}) {
	char block[1000];
	for (auto& x : block) {
		x = c;
	}

	while (count > 0) {
		auto const chunk = (count < sizeof(block)) ? count : sizeof(block);
		hash.update(wrapMemory(block, chunk));
		count -= chunk;
	}

	return hash.digest().toString();
}

}  // namespace


TEST(TestHashingSHA3, testAlgorithmName) {
	EXPECT_EQ(StringLiteral("SHA3-256"), Sha3{}.algorithm());
}

TEST(TestHashingSHA3, testDigestLength) {
	EXPECT_EQ(256U, Sha3{}.digestLength());

	auto hash = Sha3{};
	EXPECT_EQ(32U, hash.digest().size());
}

TEST(TestHashingSHA3, hashEmptyMessage) {
	EXPECT_EQ(StringLiteral("a7ffc6f8bf1ed76651c14756a061d662f580ff4de43b49fa82d80a4b80f8434a"), hexDigest(""));

	// No call to update() at all is the same as an empty message
	auto hash = Sha3{};
	EXPECT_EQ(StringLiteral("a7ffc6f8bf1ed76651c14756a061d662f580ff4de43b49fa82d80a4b80f8434a"),
			  hash.digest().toString());
}

TEST(TestHashingSHA3, hashABC) {
	EXPECT_EQ(StringLiteral("3a985da74fe225b2045c172d6bd390bd855f086e3e9d525b46bfe24511431532"), hexDigest("abc"));
}

TEST(TestHashingSHA3, hash448Bits) {
	EXPECT_EQ(StringLiteral("41c0dba2a9d6240849100376a8235e2c82e1b9998a999e21db32dd97496d3376"),
			  hexDigest("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"));
}

TEST(TestHashingSHA3, hash896Bits) {
	EXPECT_EQ(StringLiteral("916f6061fe879741ca6469b43971dfdb28b1a32dc36cb3254e812be27aad1d18"),
			  hexDigest("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
					  "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"));
}

TEST(TestHashingSHA3, hashMillionA) {
	EXPECT_EQ(StringLiteral("5c8875ae474a3634ba4fd55ec85bffd661f32aca75c6d699d0cdcb6c115891c1"),
			  hexDigestOfRepeated('a', 1000000));
}

TEST(TestHashingSHA3, hashAroundBlockBoundary) {
	// SHA3-256 absorbs 136 bytes per permutation: padding either fits in the last block or needs a new one
	EXPECT_EQ(StringLiteral("8094bb53c44cfb1e67b7c30447f9a1c33696d2463ecc1d9c92538913392843c9"),
			  hexDigestOfRepeated('a', 135));
	EXPECT_EQ(StringLiteral("3fc5559f14db8e453a0a3091edbd2bc25e11528d81c66fa570a4efdcc2695ee1"),
			  hexDigestOfRepeated('a', 136));
	EXPECT_EQ(StringLiteral("f8d6846cedd2ccfadf15c5879ef95af724d799eed7391fb1c91f95344e738614"),
			  hexDigestOfRepeated('a', 137));
}

TEST(TestHashingSHA3, updateInChunksIsSameAsOneUpdate) {
	auto const message = StringLiteral{"abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
									   "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"};
	auto const expected = hexDigest(message);

	for (MemoryView::size_type chunkSize = 1; chunkSize <= message.size(); ++chunkSize) {
		auto hash = Sha3{};
		auto const bytes = message.view();
		for (MemoryView::size_type from = 0; from < bytes.size(); from += chunkSize) {
			auto const to = (from + chunkSize < bytes.size()) ? from + chunkSize : bytes.size();
			hash.update(bytes.slice(from, to));
		}

		EXPECT_EQ(expected, hash.digest().toString()) << "chunk size " << chunkSize;
	}
}


TEST(TestHashingSHA3Digest224, testAlgorithm) {
	EXPECT_EQ(StringLiteral("SHA3-224"), Sha3_224{}.algorithm());
	EXPECT_EQ(224U, Sha3_224{}.digestLength());
	EXPECT_EQ(144U, Sha3_224::Rate);
}

TEST(TestHashingSHA3Digest224, hashKnownMessages) {
	EXPECT_EQ(StringLiteral{"6b4e03423667dbb73b6e15454f0eb1abd4597f9a1b078e3f5b5a6bc7"},
			  hexDigest<Sha3_224>(""));
	EXPECT_EQ(StringLiteral{"e642824c3f8cf24ad09234ee7d3c766fc9a3a5168d0c94ad73b46fdf"},
			  hexDigest<Sha3_224>("abc"));
	EXPECT_EQ(StringLiteral{"543e6868e1666c1a643630df77367ae5a62a85070a51c14cbf665cbc"},
			  hexDigest<Sha3_224>("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
										  "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"));
	EXPECT_EQ(StringLiteral{"d69335b93325192e516a912e6d19a15cb51c6ed5c15243e7a7fd653c"},
			  hexDigestOfRepeated<Sha3_224>('a', 1000000));
}

TEST(TestHashingSHA3Digest224, hashAroundBlockBoundary) {
	EXPECT_EQ(StringLiteral{"73b1b22b54f515f626a6abdde6af25cd4801dc6e9dc7fa3f77e1c122"},
			  hexDigestOfRepeated<Sha3_224>('a', 143));
	EXPECT_EQ(StringLiteral{"f9019111996dcf160e284e320fd6d8825cabcd41a5ffdc4c5e9d64b6"},
			  hexDigestOfRepeated<Sha3_224>('a', 144));
	EXPECT_EQ(StringLiteral{"7f0521c84aeacc8a46aba17171acbdd22522509a71c663257fbdee0e"},
			  hexDigestOfRepeated<Sha3_224>('a', 145));
}

TEST(TestHashingSHA3Digest384, testAlgorithm) {
	EXPECT_EQ(StringLiteral("SHA3-384"), Sha3_384{}.algorithm());
	EXPECT_EQ(384U, Sha3_384{}.digestLength());
	EXPECT_EQ(104U, Sha3_384::Rate);
}

TEST(TestHashingSHA3Digest384, hashKnownMessages) {
	EXPECT_EQ(StringLiteral{"0c63a75b845e4f7d01107d852e4c2485c51a50aaaa94fc61"
								"995e71bbee983a2ac3713831264adb47fb6bd1e058d5f004"},
			  hexDigest<Sha3_384>(""));
	EXPECT_EQ(StringLiteral{"ec01498288516fc926459f58e2c6ad8df9b473cb0fc08c25"
								"96da7cf0e49be4b298d88cea927ac7f539f1edf228376d25"},
			  hexDigest<Sha3_384>("abc"));
	EXPECT_EQ(StringLiteral{"79407d3b5916b59c3e30b09822974791c313fb9ecc849e40"
								"6f23592d04f625dc8c709b98b43b3852b337216179aa7fc7"},
			  hexDigest<Sha3_384>("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
										  "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"));
	EXPECT_EQ(StringLiteral{"eee9e24d78c1855337983451df97c8ad9eedf256c6334f8e"
								"948d252d5e0e76847aa0774ddb90a842190d2c558b4b8340"},
			  hexDigestOfRepeated<Sha3_384>('a', 1000000));
}

TEST(TestHashingSHA3Digest384, hashAroundBlockBoundary) {
	EXPECT_EQ(StringLiteral{"af61fb4fd1c6afe80857fcba888318a0a1426635b4509f09"
								"707e3787630bdb621655ffa54f5884088ccc000f81436414"},
			  hexDigestOfRepeated<Sha3_384>('a', 103));
	EXPECT_EQ(StringLiteral{"3a4f3b6284e571238884e95655e8c8a60e068e4059a9734a"
								"bc08823a900d161592860243f00619ae699a29092ed91a16"},
			  hexDigestOfRepeated<Sha3_384>('a', 104));
	EXPECT_EQ(StringLiteral{"cb73ab2f8f5fbb13f0e115a7062ba1644aa16534aa80d076"
								"ef27f8550deb900d89bdfa169b45073223acadb6001204d3"},
			  hexDigestOfRepeated<Sha3_384>('a', 105));
}

TEST(TestHashingSHA3Digest512, testAlgorithm) {
	EXPECT_EQ(StringLiteral("SHA3-512"), Sha3_512{}.algorithm());
	EXPECT_EQ(512U, Sha3_512{}.digestLength());
	EXPECT_EQ(72U, Sha3_512::Rate);
}

TEST(TestHashingSHA3Digest512, hashKnownMessages) {
	EXPECT_EQ(StringLiteral{"a69f73cca23a9ac5c8b567dc185a756e97c982164fe25859e0d1dcc1475c80a6"
								"15b2123af1f5f94c11e3e9402c3ac558f500199d95b6d3e301758586281dcd26"},
			  hexDigest<Sha3_512>(""));
	EXPECT_EQ(StringLiteral{"b751850b1a57168a5693cd924b6b096e08f621827444f70d884f5d0240d2712e"
								"10e116e9192af3c91a7ec57647e3934057340b4cf408d5a56592f8274eec53f0"},
			  hexDigest<Sha3_512>("abc"));
	EXPECT_EQ(StringLiteral{"afebb2ef542e6579c50cad06d2e578f9f8dd6881d7dc824d26360feebf18a4fa"
								"73e3261122948efcfd492e74e82e2189ed0fb440d187f382270cb455f21dd185"},
			  hexDigest<Sha3_512>("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
										  "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"));
	EXPECT_EQ(StringLiteral{"3c3a876da14034ab60627c077bb98f7e120a2a5370212dffb3385a18d4f38859"
								"ed311d0a9d5141ce9cc5c66ee689b266a8aa18ace8282a0e0db596c90b0a7b87"},
			  hexDigestOfRepeated<Sha3_512>('a', 1000000));
}

TEST(TestHashingSHA3Digest512, hashAroundBlockBoundary) {
	EXPECT_EQ(StringLiteral{"070faf98d2a8fddf8ed886408744dc06456096c2e045f26f3c7b010530e6bbb3"
								"db535a54d636856f4e0e1e982461cb9a7e8e57ff8895cff1619af9f0e486e28c"},
			  hexDigestOfRepeated<Sha3_512>('a', 71));
	EXPECT_EQ(StringLiteral{"a8ae722a78e10cbbc413886c02eb5b369a03f6560084aff566bd597bb7ad8c1c"
								"cd86e81296852359bf2faddb5153c0a7445722987875e74287adac21adebe952"},
			  hexDigestOfRepeated<Sha3_512>('a', 72));
	EXPECT_EQ(StringLiteral{"23e6a8815f8201dbbf6a5463be8dcadb1acea9df5f8998954e59ac9565cf6d29"
								"b17aa27a5e8b0fc06343db6122d6e544d27583ddc78504d08203217e7e65b6bd"},
			  hexDigestOfRepeated<Sha3_512>('a', 73));
}

TEST(TestHashingShake128, testAlgorithm) {
	EXPECT_EQ(StringLiteral("SHAKE128"), Shake128{}.algorithm());
	EXPECT_EQ(256U, Shake128{}.digestLength());
	EXPECT_EQ(168U, Shake128::Rate);
	EXPECT_EQ(8U, Shake128{1}.digestLength());
}

TEST(TestHashingShake128, hashKnownMessages) {
	EXPECT_EQ(StringLiteral{"7f9c2ba4e88f827d616045507605853ed73b8093f6efbc88eb1a6eacfa66ef26"},
			  hexDigest<Shake128>(""));
	EXPECT_EQ(StringLiteral{"5881092dd818bf5cf8a3ddb793fbcba74097d5c526a6d35f97b83351940f2cc8"},
			  hexDigest<Shake128>("abc"));
	EXPECT_EQ(StringLiteral{"7b6df6ff181173b6d7898d7ff63fb07b7c237daf471a5ae5602adbccef9ccf4b"},
			  hexDigest<Shake128>("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
										  "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"));
}

TEST(TestHashingShake128, hashAroundBlockBoundary) {
	EXPECT_EQ(StringLiteral{"4f5c6c53ae8190a8ff8a55b2125d28703052d10278570960c2066a905d916c34"},
			  hexDigestOfRepeated<Shake128>('a', 167));
	EXPECT_EQ(StringLiteral{"c22e11586c22b713bde373fce93314d76829de2c21d940a28eb659b8dec953a2"},
			  hexDigestOfRepeated<Shake128>('a', 168));
	EXPECT_EQ(StringLiteral{"09fc23f3acfd944380db0c7f5b1bde62d3a43c6e4c61ca9cb3dfee54904b36a8"},
			  hexDigestOfRepeated<Shake128>('a', 169));
}

TEST(TestHashingShake128, digestOfChosenLength) {
	EXPECT_EQ(StringLiteral{"58"}, hexDigest("abc", Shake128{1}));

	// A longer output takes several squeezes of 168 bytes, and starts with the shorter outputs
	auto hash = Shake128{500};
	hash.update(StringLiteral{"abc"}.view());
	auto const digest = hash.digest();
	ASSERT_EQ(500U, digest.size());
	byte const expectedTail[] = {
		0x03, 0xec, 0x6f, 0x17, 0xf0, 0xec, 0x65, 0x0a,
		0x29, 0x21, 0x98, 0x27, 0x52, 0x11, 0xa5, 0x6b
	};
	EXPECT_EQ(wrapMemory(expectedTail), digest.view().slice(484, 500));
	EXPECT_EQ(hexDigest<Shake128>("abc"), hashing::MessageDigest{digest.view().slice(0, 32)}.toString());
}

TEST(TestHashingShake128, squeezeInChunksIsSameAsOneSqueeze) {
	auto oneShot = Shake128{500};
	oneShot.update(StringLiteral{"abc"}.view());
	auto const expected = oneShot.digest();

	for (MemoryView::size_type chunkSize : {1U, 7U, 8U, 167U, 168U, 169U, 500U}) {
		auto hash = Shake128{};
		hash.update(StringLiteral{"abc"}.view());

		byte output[500];
		auto outputView = wrapMemory(output);
		for (MemoryView::size_type from = 0; from < sizeof(output); from += chunkSize) {
			auto const to = (from + chunkSize < sizeof(output)) ? from + chunkSize : sizeof(output);
			hash.squeeze(outputView.slice(from, to));
		}

		EXPECT_EQ(expected.view(), MemoryView{outputView}) << "chunk size " << chunkSize;
	}
}

TEST(TestHashingShake128, updateAfterOutputIsAnError) {
	auto hash = Shake128{};
	byte output[4];
	hash.squeeze(wrapMemory(output));

	EXPECT_ANY_THROW(hash.update(StringLiteral{"abc"}.view()));
}

TEST(TestHashingShake256, testAlgorithm) {
	EXPECT_EQ(StringLiteral("SHAKE256"), Shake256{}.algorithm());
	EXPECT_EQ(512U, Shake256{}.digestLength());
	EXPECT_EQ(136U, Shake256::Rate);
	EXPECT_EQ(8U, Shake256{1}.digestLength());
}

TEST(TestHashingShake256, hashKnownMessages) {
	EXPECT_EQ(StringLiteral{"46b9dd2b0ba88d13233b3feb743eeb243fcd52ea62b81b82b50c27646ed5762f"
								"d75dc4ddd8c0f200cb05019d67b592f6fc821c49479ab48640292eacb3b7c4be"},
			  hexDigest<Shake256>(""));
	EXPECT_EQ(StringLiteral{"483366601360a8771c6863080cc4114d8db44530f8f1e1ee4f94ea37e78b5739"
								"d5a15bef186a5386c75744c0527e1faa9f8726e462a12a4feb06bd8801e751e4"},
			  hexDigest<Shake256>("abc"));
	EXPECT_EQ(StringLiteral{"98be04516c04cc73593fef3ed0352ea9f6443942d6950e29a372a681c3deaf45"
								"35423709b02843948684e029010badcc0acd8303fc85fdad3eabf4f78cae1656"},
			  hexDigest<Shake256>("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
										  "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"));
}

TEST(TestHashingShake256, hashAroundBlockBoundary) {
	EXPECT_EQ(StringLiteral{"55b991ece1e567b6e7c2c714444dd201cd51f4f3832d08e1d26bebc63e07a3d7"
								"ddeed4a5aa6df7a15f89f2050566f75d9cf1a4dea4ed1f578df0985d5706d49e"},
			  hexDigestOfRepeated<Shake256>('a', 135));
	EXPECT_EQ(StringLiteral{"8fcc5a08f0a1f6827c9cf64ee8d16e0443106359ca6c8efd230759256f44996a"
								"703c7fa566b8308f7050f4c717418c5ef75f512d1ba01f4f1ff5984e1bc89efd"},
			  hexDigestOfRepeated<Shake256>('a', 136));
	EXPECT_EQ(StringLiteral{"a44e1a438dad6273d540be65ee26386c59588efb09139dc086385d2db0c25782"
								"1b522ae4b16246bcd0f4ef921a1883ccce79f29a70192e9085e9d282bc12b326"},
			  hexDigestOfRepeated<Shake256>('a', 137));
}

TEST(TestHashingShake256, digestOfChosenLength) {
	EXPECT_EQ(StringLiteral{"48"}, hexDigest("abc", Shake256{1}));

	// A longer output takes several squeezes of 136 bytes, and starts with the shorter outputs
	auto hash = Shake256{500};
	hash.update(StringLiteral{"abc"}.view());
	auto const digest = hash.digest();
	ASSERT_EQ(500U, digest.size());
	byte const expectedTail[] = {
		0x60, 0x88, 0xe2, 0x02, 0x03, 0xae, 0xba, 0xfa,
		0x8e, 0x9d, 0xff, 0xa9, 0x4e, 0xd3, 0x5e, 0xf1
	};
	EXPECT_EQ(wrapMemory(expectedTail), digest.view().slice(484, 500));
	EXPECT_EQ(hexDigest<Shake256>("abc"), hashing::MessageDigest{digest.view().slice(0, 64)}.toString());
}

TEST(TestHashingShake256, squeezeInChunksIsSameAsOneSqueeze) {
	auto oneShot = Shake256{500};
	oneShot.update(StringLiteral{"abc"}.view());
	auto const expected = oneShot.digest();

	for (MemoryView::size_type chunkSize : {1U, 7U, 8U, 135U, 136U, 137U, 500U}) {
		auto hash = Shake256{};
		hash.update(StringLiteral{"abc"}.view());

		byte output[500];
		auto outputView = wrapMemory(output);
		for (MemoryView::size_type from = 0; from < sizeof(output); from += chunkSize) {
			auto const to = (from + chunkSize < sizeof(output)) ? from + chunkSize : sizeof(output);
			hash.squeeze(outputView.slice(from, to));
		}

		EXPECT_EQ(expected.view(), MemoryView{outputView}) << "chunk size " << chunkSize;
	}
}

TEST(TestHashingShake256, updateAfterOutputIsAnError) {
	auto hash = Shake256{};
	byte output[4];
	hash.squeeze(wrapMemory(output));

	EXPECT_ANY_THROW(hash.update(StringLiteral{"abc"}.view()));
}

TEST(TestHashingSHA3, digestTwiceIsAnError) {
	auto hash = Sha3_512{};
	auto const digest = hash.digest();
	EXPECT_EQ(64U, digest.size());

	EXPECT_ANY_THROW(hash.digest());
	EXPECT_ANY_THROW(hash.update(StringLiteral{"abc"}.view()));
}

TEST(TestHashingSHA3, sha3IsSha3_256) {
	static_assert(std::is_same_v<Sha3, Sha3_256>);
	EXPECT_EQ(StringLiteral("SHA3-256"), Sha3_256{}.algorithm());
}

