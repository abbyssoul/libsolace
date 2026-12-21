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
 *	@file		memoryManger.cpp
 *	@brief		Implementation of MemoryManger
 ******************************************************************************/
#include "solace/memoryManager.hpp"
#include "solace/posixErrorDomain.hpp"

#include <cstdlib>

#if defined(SOLACE_PLATFORM_WIN)
#include <windows.h>
#else
#include <unistd.h>
#endif


using namespace Solace;


MemoryManager::MemoryManager(size_type allowedCapacity)
    : _capacity{allowedCapacity}
    , _size{}
    , _isLocked{false}
    , _disposer(*this)
{
    auto const totalAvaliableMemory = getPageSize() * getNbPages();
    assertTrue(_capacity < totalAvaliableMemory, "allowedCapacity can't be more then total system's memory");
}


MemoryManager& MemoryManager::swap(MemoryManager& rhs) noexcept {
    using std::swap;

    swap(_capacity, rhs._capacity);
    swap(_size, rhs._size);
    swap(_isLocked, rhs._isLocked);

    return (*this);
}


#if defined(SOLACE_PLATFORM_WIN)

namespace /* anonymous */ {

MEMORYSTATUSEX
memoryStatus() {
	auto status = MEMORYSTATUSEX{};
	status.dwLength = sizeof(status);
	assertTrue(GlobalMemoryStatusEx(&status) != 0, "GlobalMemoryStatusEx");

	return status;
}

}  // anonymous namespace


MemoryManager::size_type MemoryManager::getPageSize() const {
	auto info = SYSTEM_INFO{};
	GetSystemInfo(&info);

	return narrow_cast<size_type>(info.dwPageSize);
}


MemoryManager::size_type MemoryManager::getNbPages() const {
	return narrow_cast<size_type>(memoryStatus().ullTotalPhys / getPageSize());
}


MemoryManager::size_type MemoryManager::getNbAvailablePages() const {
	return narrow_cast<size_type>(memoryStatus().ullAvailPhys / getPageSize());
}

#else

MemoryManager::size_type MemoryManager::getPageSize() const {
	auto const res = sysconf(_SC_PAGESIZE);
	assertErrno(res >= 0, "sysconf(_SC_PAGESIZE)");

	return narrow_cast<size_type>(res);
}


MemoryManager::size_type MemoryManager::getNbPages() const {
    auto const res = sysconf(_SC_PHYS_PAGES);
    assertErrno(res >= 0, "sysconf(_SC_PHYS_PAGES)");

    // By now it is safe to cast to unsigned type as we have checked for negative values above.
    return static_cast<MemoryManager::size_type>(res);
}

MemoryManager::size_type MemoryManager::getNbAvailablePages() const {
#ifdef SOLACE_PLATFORM_LINUX
    auto const res = sysconf(_SC_AVPHYS_PAGES);
    assertErrno(res >= 0, "sysconf(_SC_AVPHYS_PAGES)");

    // By now it is safe to cast to unsigned type as we have checked for negative values above.
    return static_cast<MemoryManager::size_type>(res);
#else
    return 0;
#endif
}

#endif  // SOLACE_PLATFORM_WIN


void
MemoryManager::HeapMemoryDisposer::dispose(MemoryView* view) const {
    _self->free(view);
}


void MemoryManager::free(MemoryView* view) {
    auto const size = view->size();
	::free(const_cast<MemoryView::MutableMemoryAddress>(view->dataAddress()));

    _size -= size;
}


Result<MemoryResource, Error>
MemoryManager::allocate(size_type nbBytes) noexcept {
	if (limit() < nbBytes) {
		return makeError(GenericError::NOMEM, "allocate dataSize");
	}

	if (isLocked()) {
		return makeError(GenericError::PERM, "locked");
	}

	auto data = ::malloc(nbBytes);
	if (!data && nbBytes) {
		return makeError(GenericError::NOMEM, "malloc failed");
	}

	_size += nbBytes;

	return {types::okTag, in_place, wrapMemory(data, nbBytes), &_disposer};
}


void MemoryManager::lock() {
    _isLocked = true;
}

bool MemoryManager::isLocked() const noexcept{
    return _isLocked;
}


void MemoryManager::unlock() {
    _isLocked = false;
}


MemoryManager&
Solace::getSystemHeapMemoryManager() {
    // FIXME(abbyssoul): Get actual ammount of memory here
    static MemoryManager globalMemoryManager{16*1024*1024};

    return globalMemoryManager;
}
