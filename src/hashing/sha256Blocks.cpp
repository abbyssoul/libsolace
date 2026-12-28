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
 * libSolace
 *	@file		hashing/sha256Blocks.cpp
 *	@brief		SHA-256 with the instructions of x86 (SHA-NI) and 64-bit ARM processors.
 ******************************************************************************/
#include "hashing/sha256Blocks.hpp"

#if defined(__x86_64__) || defined(_M_X64)
#	define SOLACE_SHA256_X86
#	include <immintrin.h>
#	if defined(_MSC_VER)
#		include <intrin.h>
#	else
#		include <cpuid.h>
#	endif
#elif defined(__aarch64__) && defined(__ARM_NEON) && (defined(__linux__) || defined(__ARM_FEATURE_SHA2))
#	define SOLACE_SHA256_ARM
#	include <arm_neon.h>
#	if !defined(__ARM_FEATURE_SHA2)
#		include <asm/hwcap.h>
#		include <sys/auxv.h>
#	endif
#endif

// The rest of the library has to run on processors without these instructions, so only one function may use them.
#if defined(SOLACE_SHA256_X86) && !defined(_MSC_VER)
#	define SOLACE_SHA256_TARGET __attribute__((target("sha,sse4.1,ssse3")))
#elif defined(SOLACE_SHA256_ARM) && !defined(__ARM_FEATURE_SHA2)
#	if defined(__clang__)
#		define SOLACE_SHA256_TARGET __attribute__((target("sha2")))
#	else
#		define SOLACE_SHA256_TARGET __attribute__((target("+crypto")))
#	endif
#else
#	define SOLACE_SHA256_TARGET
#endif


namespace Solace {
namespace hashing {
namespace block {

#if defined(SOLACE_SHA256_X86)
namespace /* anonymous */ {

SOLACE_SHA256_TARGET
void
sha256X86(uint32 (&state)[8], byte const* data) noexcept {
	auto const load  = [](void const* from) { return _mm_loadu_si128(static_cast<__m128i const*>(from)); };
	auto const store = [](void* to, __m128i value) { _mm_storeu_si128(static_cast<__m128i*>(to), value); };

	// The instructions want the words of the state as ABEF and CDGH.
	auto const dcba  = _mm_shuffle_epi32(load(&state[0]), 0xB1);
	auto const hgfe  = _mm_shuffle_epi32(load(&state[4]), 0x1B);
	auto const abef0 = _mm_alignr_epi8(dcba, hgfe, 8);
	auto const cdgh0 = _mm_blend_epi16(hgfe, dcba, 0xF0);

	auto const bigEndian = _mm_set_epi64x(0x0C0D0E0F08090A0BLL, 0x0405060700010203LL);
	auto w0 = _mm_shuffle_epi8(load(data), bigEndian);
	auto w1 = _mm_shuffle_epi8(load(data + 16), bigEndian);
	auto w2 = _mm_shuffle_epi8(load(data + 32), bigEndian);
	auto w3 = _mm_shuffle_epi8(load(data + 48), bigEndian);

	auto abef = abef0;
	auto cdgh = cdgh0;
	for (int i = 0; i < 16; ++i) {  // Four rounds each time
		auto const input = _mm_add_epi32(w0, load(&Sha256Constants[4 * i]));
		cdgh = _mm_sha256rnds2_epu32(cdgh, abef, input);
		abef = _mm_sha256rnds2_epu32(abef, cdgh, _mm_shuffle_epi32(input, 0x0E));

		auto const sum  = _mm_add_epi32(_mm_sha256msg1_epu32(w0, w1), _mm_alignr_epi8(w3, w2, 4));
		auto const next = _mm_sha256msg2_epu32(sum, w3);
		w0 = w1;
		w1 = w2;
		w2 = w3;
		w3 = next;
	}

	auto const feba = _mm_shuffle_epi32(_mm_add_epi32(abef, abef0), 0x1B);
	auto const dchg = _mm_shuffle_epi32(_mm_add_epi32(cdgh, cdgh0), 0xB1);
	store(&state[0], _mm_blend_epi16(feba, dchg, 0xF0));
	store(&state[4], _mm_alignr_epi8(dchg, feba, 8));
}

}  // anonymous namespace


Sha256Function
findSha256Instructions() noexcept {
	constexpr uint32 Ssse3 = 1U << 9U;    // Leaf 1, ECX
	constexpr uint32 Sse41 = 1U << 19U;   // Leaf 1, ECX
	constexpr uint32 Sha   = 1U << 29U;   // Leaf 7, EBX

	uint32 features = 0;
	uint32 extended = 0;
#if defined(_MSC_VER)
	int registers[4]{};
	__cpuid(registers, 0);
	if (registers[0] < 7) {
		return nullptr;
	}
	__cpuid(registers, 1);
	features = static_cast<uint32>(registers[2]);
	__cpuidex(registers, 7, 0);
	extended = static_cast<uint32>(registers[1]);
#else
	uint32 eax = 0;
	uint32 ebx = 0;
	uint32 ecx = 0;
	uint32 edx = 0;
	if (__get_cpuid(1, &eax, &ebx, &ecx, &edx) == 0) {
		return nullptr;
	}
	features = ecx;
	if (__get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx) == 0) {
		return nullptr;
	}
	extended = ebx;
#endif
	auto const isUsable = (features & Ssse3) && (features & Sse41) && (extended & Sha);

	return isUsable ? &sha256X86 : nullptr;
}

#elif defined(SOLACE_SHA256_ARM)
namespace /* anonymous */ {

SOLACE_SHA256_TARGET
void
sha256Arm(uint32 (&state)[8], byte const* data) noexcept {
	auto const abcd0 = vld1q_u32(&state[0]);
	auto const efgh0 = vld1q_u32(&state[4]);

	auto const load = [data](int at) { return vreinterpretq_u32_u8(vrev32q_u8(vld1q_u8(data + at))); };
	auto       w0   = load(0);
	auto       w1   = load(16);
	auto       w2   = load(32);
	auto       w3   = load(48);

	auto abcd = abcd0;
	auto efgh = efgh0;
	for (int i = 0; i < 16; ++i) {  // Four rounds each time
		auto const input    = vaddq_u32(w0, vld1q_u32(&Sha256Constants[4 * i]));
		auto const previous = abcd;
		abcd = vsha256hq_u32(abcd, efgh, input);
		efgh = vsha256h2q_u32(efgh, previous, input);

		auto const next = vsha256su1q_u32(vsha256su0q_u32(w0, w1), w2, w3);
		w0 = w1;
		w1 = w2;
		w2 = w3;
		w3 = next;
	}

	vst1q_u32(&state[0], vaddq_u32(abcd, abcd0));
	vst1q_u32(&state[4], vaddq_u32(efgh, efgh0));
}

}  // anonymous namespace


Sha256Function
findSha256Instructions() noexcept {
#if defined(__ARM_FEATURE_SHA2)
	return &sha256Arm;
#else
	return (getauxval(AT_HWCAP) & HWCAP_SHA2) ? &sha256Arm : nullptr;
#endif
}

#else

Sha256Function
findSha256Instructions() noexcept {
	return nullptr;
}

#endif

}  // namespace block
}  // namespace hashing
}  // namespace Solace
