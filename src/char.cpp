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
 * libSolace
 *	@file		char.cpp
 *	@brief		Implementation of Unicode character type
*******************************************************************************/
#include "solace/char.hpp"

#include "solace/mutableMemoryView.hpp"

#include <cctype>
#include <cstring>


using namespace Solace;

namespace /*anonymous*/ {

// Rune size lengths table
static const uint8 kRuneLengths[] = {
// 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 3, 3, 4, 0
};

static const int kMasks[]  = {0x00, 0x7f, 0x1f,  0x0f,	 0x07};
static const int kShiftc[] = {   0,	  18,	12,		6,		0};



typedef struct {
	byte mask;    /* char data will be bitwise AND with this */
	byte lead;    /* start bytes of current char in utf-8 encoded character */
	uint32_t beg; /* beginning of codepoint range */
	uint32_t end; /* end of codepoint range */
	int bits_stored; /* the number of bits from the codepoint that fits in char */
} utf_t;

utf_t utf[] = {
	/*mask        lead        beg      end       bits */
	{0b00111111, 0b10000000, 0,       0,        6    },
	{0b01111111, 0b00000000, 0000,    0177,     7    },
	{0b00011111, 0b11000000, 0200,    03777,    5    },
	{0b00001111, 0b11100000, 04000,   0177777,  4    },
	{0b00000111, 0b11110000, 0200000, 04177777, 3    },
};


//! Code point encoded in place of one that UTF-8 can not represent.
constexpr Char::value_type ReplacementCodePoint = 0xFFFD;

/// Number of UTF-8 bytes needed to encode the code point, or 0 if it is out of range.
Char::size_type
codepoint_len(Char::value_type cp) noexcept {
	// utf[0] describes continuation bytes, so lead byte ranges start at 1.
	for (Char::size_type len = 1; len < 5; ++len) {
		if ((cp >= utf[len].beg) && (cp <= utf[len].end)) {
			return len;
		}
	}

	return 0;
}

void
to_utf8(MutableMemoryView dest, Char::value_type cp) {
	auto bytes = codepoint_len(cp);
	if (bytes == 0) {
		cp = ReplacementCodePoint;
		bytes = codepoint_len(cp);
	}

	auto const tailBits = utf[0].bits_stored;
	auto shift = tailBits * (bytes - 1);
	dest[0] = static_cast<byte>(((cp >> shift) & utf[bytes].mask) | utf[bytes].lead);

	for (Char::size_type i = 1; i < bytes; ++i) {
		shift -= tailBits;
		dest[i] = static_cast<byte>(((cp >> shift) & utf[0].mask) | utf[0].lead);
	}
}

}  // namespace



Char::Char(value_type cp) noexcept
	: _value{cp}
{
// TODO(abbyssoul): Encoding::Utf8::encode(_bytes, codePoint);
	to_utf8(wrapMemory(_bytes), cp);
}

Char::Char(char c) {
    memset(_bytes, 0, sizeof(_bytes));
    _bytes[0] = static_cast<byte>(c);
}


Char::Char(MemoryView bytes)
	: _value{0}
{
	auto runeBytes = bytes.slice(0, kMaxNbBytes);
	for (MemoryView::size_type i = 0; i < runeBytes.size(); ++i) {
		_bytes[i] = runeBytes[i];
    }
}


Char& Char::swap(Char& rhs) noexcept {
    std::swap(_value, rhs._value);

    return *this;
}


MemoryView Char::bytes() const noexcept {
	return wrapMemory(_bytes, kRuneLengths[_bytes[0] >> 3]);
}


Char::value_type
Char::codePoint() const noexcept {
	auto const len = kRuneLengths[_bytes[0] >> 3];

	value_type result;
	result  = static_cast<value_type>(_bytes[0] & kMasks[len]) << 18;
	result |= static_cast<value_type>(_bytes[1] & 0x3f) << 12;
	result |= static_cast<value_type>(_bytes[2] & 0x3f) <<  6;
	result |= static_cast<value_type>(_bytes[3] & 0x3f) <<  0;
	result >>= kShiftc[len];

	return result;
}



bool Char::isDigit() const noexcept {
	return std::isdigit(_value);
}


bool Char::isXDigit() const noexcept {
	return std::isxdigit(_value);
}


bool Char::isLetter() const noexcept {
	return std::isalpha(_value);
}


bool Char::isLetterOrDigit() const noexcept {
	return std::isalnum(_value);
}


bool Char::isUpperCase() const noexcept {
	return std::isupper(_value);
}


bool Char::isLowerCase() const noexcept {
	return std::islower(_value);
}


bool Char::isWhitespace() const noexcept {
	return std::isspace(_value);
}


bool Char::isSymbol() const noexcept {
    return (isLetterOrDigit() || ((_bytes[0] == '_') && (_bytes[1] == 0)));
}


bool Char::isFirstSymbol() const noexcept {
    return (isLetter() || ((_bytes[0] == '_') && (_bytes[1] == 0)));
}


bool Char::isNewLine() const noexcept {
    return ((_bytes[0] == '\n') && (_bytes[1] == 0));
}


bool Char::isCntrl() const noexcept {
	return std::iscntrl(_value);
}


bool Char::isGraphical() const noexcept {
	return std::isgraph(_value);
}


bool Char::isPrintable() const noexcept {
	return std::isprint(_value);
}


bool Char::isPunctuation() const noexcept {
	return std::ispunct(_value);
}


Char Char::toLower() const {
    return static_cast<value_type>(tolower(_value));
}


Char Char::toUpper() const {
    return static_cast<value_type>(toupper(_value));
}
