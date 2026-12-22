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
 *	@file		env.cpp
 *	@brief		Implementation of Env class
 ******************************************************************************/
#include "solace/env.hpp"
#include "solace/posixErrorDomain.hpp"


#include <cerrno>
#include <cstdlib>
#include <cstring>

#if !defined(SOLACE_PLATFORM_WIN)
#include <unistd.h>
#endif


using namespace Solace;


#if defined(SOLACE_PLATFORM_WIN)
// The Windows CRT has no setenv/unsetenv/clearenv: implement them on top of _putenv_s.
#define environ _environ

namespace /* anonymous */ {

// POSIX reports a bad name with EINVAL. The Windows CRT treats a null name as a contract violation and
// terminates the process (0xC0000409), so names are checked before they reach it.
bool
isValidName(char const* name) noexcept {
	return (name != nullptr) && (*name != '\0') && (std::strchr(name, '=') == nullptr);
}

int
failWith(int errorCode) noexcept {
	errno = errorCode;

	return -1;
}

int setenv(char const* name, char const* value, int replace) {
	if (!isValidName(name) || value == nullptr) {
		return failWith(EINVAL);
	}

	// _putenv_s deletes a variable given an empty value: the CRT environment can not hold an empty one.
	if (*value == '\0') {
		return failWith(EINVAL);
	}

	if (!replace && std::getenv(name) != nullptr) {
		return 0;
	}

	auto const err = _putenv_s(name, value);
	return (err == 0) ? 0 : failWith(err);
}

int unsetenv(char const* name) {
	if (!isValidName(name)) {
		return failWith(EINVAL);
	}

	auto const err = _putenv_s(name, "");
	return (err == 0) ? 0 : failWith(err);
}

int clearenv() {
	errno = ENOSYS;

	return -1;
}

}  // anonymous namespace

#elif defined(__APPLE__)
# include <crt_externs.h>
# define environ (*_NSGetEnviron())
int clearenv(void) {
    environ[0] = nullptr;
    return 0;
}
#elif defined SOLACE_PLATFORM_BSD
extern char **environ;
int clearenv(void) {
    environ[0] = nullptr;
    return 0;
}
#else
extern char** environ;
#endif





Env::Iterator&
Env::Iterator::operator++ () {
	assertIndexInRange(_index, _size, "iterator++");

    ++_index;

    return *this;
}


Env::Var
Env::Iterator::operator-> () const {
	assertIndexInRange(_index, _size, "iterator->");

	auto	   var		 = Env::Var{};
	auto const entry	 = environ[_index];
	auto const delimiter = std::strchr(entry, '=');
	if (delimiter) {
		auto const name	 = makeStringView(entry, static_cast<MemoryView::size_type>(delimiter - entry));
		auto const value = makeStringView(delimiter + 1);
		if (name && value) {
			var = {*name, *value};
		}
	}

	return var;
}


Env::Env() noexcept
{
}


Optional<StringView>
Env::get(StringView name) const noexcept {
    for (auto e : *this) {
        if (e.name.equals(name))
            return Optional<StringView>{e.value};
    }

    return none;

//    auto value =
//    #ifdef SOLACE_PLATFORM_LINUX
//        secure_getenv(name.data());
//    #else
//        getenv(name.data());
//    #endif

//    return (value != nullptr)
//            ? Optional<StringView>{value}
//            : none;
}


Result<void, Error>
Env::set(StringView name, StringView value, bool replace) noexcept {
    return (setenv(name.data(), value.empty() ? "" : value.data(), replace) == 0)
            ? none
            : Result<void, Error>{makeErrno("setenv")};
}


Result<void, Error> Env::unset(StringView name) noexcept {
    return (unsetenv(name.empty() ? "" : name.data()) == 0)
            ? none
            : Result<void, Error>{makeErrno("unsetenv")};
}


// cppcheck-suppress unusedFunction
Result<void, Error>
Env::clear() noexcept {
    return (clearenv() == 0)
        ? none
        : Result<void, Error>{makeErrno("clearenv")};
}


Env::size_type
Env::size() const noexcept {
    size_type environSize = 0;

    // NOTE: Unbounded loop OMG!
    while (environ && environ[environSize]) {
        ++environSize;
    }

    return environSize;
}
