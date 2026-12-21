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
 * libSolace Unit Test Suite
 *	@file test/typeDesign.hpp
 *	@brief		Compile-time checks of the design rules that library types follow.
 ******************************************************************************/
#pragma once
#ifndef SOLACE_TEST_TYPEDESIGN_HPP
#define SOLACE_TEST_TYPEDESIGN_HPP

#include <type_traits>


/// A resource-owning type: it can be moved without throwing, but never copied.
template <typename T>
constexpr bool IsMoveOnly = !std::is_copy_constructible_v<T>
		&& !std::is_copy_assignable_v<T>
		&& std::is_nothrow_move_constructible_v<T>
		&& std::is_nothrow_move_assignable_v<T>;


/// A value or view type: it can be copied and moved without throwing.
template <typename T>
constexpr bool IsNothrowCopyable = std::is_nothrow_copy_constructible_v<T>
		&& std::is_nothrow_copy_assignable_v<T>
		&& std::is_nothrow_move_constructible_v<T>
		&& std::is_nothrow_move_assignable_v<T>;

#endif  // SOLACE_TEST_TYPEDESIGN_HPP
