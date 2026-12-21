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
 *	@file		solace/details/byteOrder.hpp
 *	@brief		Compile-time host byte order and unaligned little/big-endian loads and stores.
 * Note: Not to be included directly.
 ******************************************************************************/
#pragma once
#ifndef SOLACE_DETAILS_BYTEORDER_HPP
#define SOLACE_DETAILS_BYTEORDER_HPP

#include "solace/types.hpp"

#include <cstring>  // memcpy
#include <type_traits>

#if defined(_MSC_VER) && !defined(__clang__)
#include <stdlib.h>  // _byteswap_ushort/_byteswap_ulong/_byteswap_uint64
#endif


namespace Solace {
namespace details {

//! True if the target stores multi-byte values most significant byte first.
//! MSVC only targets little-endian platforms (x86, x64, ARM, ARM64).
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__)
inline constexpr bool IsBigEndianHost = (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__);
#else
inline constexpr bool IsBigEndianHost = false;
#endif


//! Reverse the byte order of an unsigned integer: one instruction on every supported compiler.
inline uint8  byteSwap(uint8 value) noexcept { return value; }

#if defined(_MSC_VER) && !defined(__clang__)
inline uint16 byteSwap(uint16 value) noexcept { return _byteswap_ushort(value); }
inline uint32 byteSwap(uint32 value) noexcept { return _byteswap_ulong(value); }
inline uint64 byteSwap(uint64 value) noexcept { return _byteswap_uint64(value); }
#else
inline uint16 byteSwap(uint16 value) noexcept { return __builtin_bswap16(value); }
inline uint32 byteSwap(uint32 value) noexcept { return __builtin_bswap32(value); }
inline uint64 byteSwap(uint64 value) noexcept { return __builtin_bswap64(value); }
#endif


/// Read an unsigned integer stored little-endian at a possibly unaligned address.
template <typename T>
T
loadLE(byte const* bytes) noexcept {
	static_assert(std::is_unsigned_v<T>, "Byte order conversion is defined for unsigned integers");
	T value;
	std::memcpy(&value, bytes, sizeof(value));

	if constexpr (IsBigEndianHost) {
		return byteSwap(value);
	} else {
		return value;
	}
}

/// Read an unsigned integer stored big-endian at a possibly unaligned address.
template <typename T>
T
loadBE(byte const* bytes) noexcept {
	static_assert(std::is_unsigned_v<T>, "Byte order conversion is defined for unsigned integers");
	T value;
	std::memcpy(&value, bytes, sizeof(value));

	if constexpr (IsBigEndianHost) {
		return value;
	} else {
		return byteSwap(value);
	}
}

/// Write an unsigned integer little-endian to a possibly unaligned address.
template <typename T>
void
storeLE(byte* bytes, T value) noexcept {
	static_assert(std::is_unsigned_v<T>, "Byte order conversion is defined for unsigned integers");
	if constexpr (IsBigEndianHost) {
		value = byteSwap(value);
	}

	std::memcpy(bytes, &value, sizeof(value));
}

/// Write an unsigned integer big-endian to a possibly unaligned address.
template <typename T>
void
storeBE(byte* bytes, T value) noexcept {
	static_assert(std::is_unsigned_v<T>, "Byte order conversion is defined for unsigned integers");
	if constexpr (!IsBigEndianHost) {
		value = byteSwap(value);
	}

	std::memcpy(bytes, &value, sizeof(value));
}

}  // namespace details
}  // namespace Solace
#endif  // SOLACE_DETAILS_BYTEORDER_HPP
