set(TEST_SOURCE_FILES
        main_gtest.cpp
        mockTypes.cpp
        ci/teamcity_messages.cpp
        ci/teamcity_gtest.cpp

        test_atom.cpp
        test_assert.cpp
        test_stringView.cpp
        test_variableSpan.cpp
        test_error.cpp
        test_exception.cpp
        test_optional.cpp
        test_result.cpp

        test_memoryView.cpp
        test_memoryResource.cpp
        test_memoryManager.cpp

        test_array.cpp
        test_arrayView.cpp
        test_vector.cpp
        test_inplaceVector.cpp
        test_dictionary.cpp
        test_base16.cpp
        test_base32.cpp
        test_base64.cpp
        test_byteBuffer.cpp
        test_byteReader.cpp
        test_byteOrder.cpp
        test_byteWriter.cpp
        test_uuid.cpp
        test_char.cpp
        test_string.cpp
        test_stringBuilder.cpp
        test_path.cpp
        test_env.cpp
        test_version.cpp
        test_dialstring.cpp

        hashing/test_md5.cpp
        hashing/test_murmur3.cpp
        hashing/test_sha1.cpp
        hashing/test_sha256.cpp
        hashing/test_hmac.cpp
        hashing/test_sha3.cpp
        )

enable_testing()
find_package(GTest REQUIRED)

add_executable(test_${PROJECT_NAME} EXCLUDE_FROM_ALL ${TEST_SOURCE_FILES})

target_link_libraries(test_${PROJECT_NAME}
    ${PROJECT_NAME}
    GTest::gtest
    $<$<PLATFORM_ID:Linux>:rt>
    )

# Private headers of the library sources: the two ways to compute SHA-256 are compared.
target_include_directories(test_${PROJECT_NAME} PRIVATE ${PROJECT_SOURCE_DIR}/src)

# Windows has no RPATH: put the library DLL next to the test so the loader finds it.
# A missing DLL raises a "DLL not found" system dialog, which blocks forever on a CI runner.
get_target_property(SOLACE_LIBRARY_TYPE ${PROJECT_NAME} TYPE)
if (WIN32 AND SOLACE_LIBRARY_TYPE STREQUAL "SHARED_LIBRARY")
  add_custom_command(TARGET test_${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:${PROJECT_NAME}> $<TARGET_FILE_DIR:test_${PROJECT_NAME}>)
endif()

add_test(
    NAME test_${PROJECT_NAME}
    COMMAND test_${PROJECT_NAME}
)

