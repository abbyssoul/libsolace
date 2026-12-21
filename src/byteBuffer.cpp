/*
*  Copyright 2022 Ivan Ryabov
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
 *	@file		byteBuffer.cpp
 *	@brief		Implementation of a ByteBuffer
 ******************************************************************************/
#include "solace/byteBuffer.hpp"

#include <cstring>  // memmove
#include <algorithm>  // std::min


using namespace Solace;

MemoryView::size_type
Solace::copyMinBytes(MutableMemoryView dest, MemoryView src) noexcept {
	auto const byteToMove = std::min(dest.size(), src.size());

	if (byteToMove > 0) {
		std::memmove(dest.dataAddress(), src.dataAddress(), byteToMove);
	}

	return byteToMove;
}

