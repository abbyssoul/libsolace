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
 *	@file		hashing/sha256Blocks.hpp
 *	@brief		Private: SHA-256 of one block, in portable code and with the instructions some processors have for it.
 ******************************************************************************/
#pragma once
#ifndef SOLACE_HASHING_SHA256BLOCKS_HPP
#define SOLACE_HASHING_SHA256BLOCKS_HPP

#include "solace/types.hpp"


namespace Solace {
namespace hashing {
namespace block {

/// Add a block of 64 bytes to the state of a SHA-256 hash.
using Sha256Function = void (*)(uint32 (&state)[8], byte const* data) noexcept;

extern uint32 const Sha256Constants[64];

void sha256Portable(uint32 (&state)[8], byte const* data) noexcept;

/// @return The function that uses instructions for SHA-256, or nullptr if this processor has none.
Sha256Function findSha256Instructions() noexcept;

}  // namespace block
}  // namespace hashing
}  // namespace Solace
#endif  // SOLACE_HASHING_SHA256BLOCKS_HPP
