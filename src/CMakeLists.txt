
set(SOURCE_FILES
        assert.cpp
        exception.cpp
        errorDomain.cpp
        systemErrorDomain.cpp
        error.cpp
        errorString.cpp
        atom.cpp
        char.cpp

        memoryView.cpp
        mutableMemoryView.cpp
        memoryResource.cpp
        memoryManager.cpp
        byteReader.cpp
        byteWriter.cpp
        byteBuffer.cpp

        array.cpp
        base16.cpp
        base32.cpp
        base64.cpp
        string.cpp
        stringBuilder.cpp
        stringView.cpp

        version.cpp
        path.cpp
        encoder.cpp
        env.cpp
        uuid.cpp
        dialstring.cpp

        hashing/messageDigest.cpp
        hashing/md5.cpp
        hashing/murmur3.cpp
        hashing/sha1.cpp
        hashing/sha2.cpp
        hashing/sha256Blocks.cpp
        hashing/hmac.cpp
        hashing/keccak.cpp
        hashing/sha3.cpp
        )

add_library(${PROJECT_NAME} ${SOURCE_FILES})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    SOLACE_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    SOLACE_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    SOLACE_VERSION_PATCH=${PROJECT_VERSION_PATCH})
if(CMAKE_SYSTEM_NAME MATCHES "^(Linux|FreeBSD)$")
  target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()
set_target_properties(${PROJECT_NAME} PROPERTIES EXPORT_NAME libsolace)

# A shared build marks its data symbols for DLL export/import (see SOLACE_DATA_API).
get_target_property(SOLACE_LIBRARY_TYPE ${PROJECT_NAME} TYPE)
if (SOLACE_LIBRARY_TYPE STREQUAL "SHARED_LIBRARY")
  target_compile_definitions(${PROJECT_NAME} PUBLIC SOLACE_SHARED)
endif()
target_include_directories(${PROJECT_NAME} PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
# Private headers shared between library sources (not installed).
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

install(TARGETS ${PROJECT_NAME} EXPORT libsolaceTargets
        PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})

install(EXPORT libsolaceTargets FILE libsolaceConfig.cmake NAMESPACE libsolace::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libsolace)
