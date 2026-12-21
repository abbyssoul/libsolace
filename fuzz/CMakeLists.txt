# libFuzzer targets for the parsers and decoders that take untrusted input.
# Configure with -DSOLACE_BUILD_FUZZERS=ON using Clang. Run a target with its seed corpus, for example:
#   ./fuzz/fuzz_base64 -max_len=4096 corpus-dir ../fuzz/corpus/base64

if (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "SOLACE_BUILD_FUZZERS requires Clang (libFuzzer)")
endif()

set(SOLACE_FUZZ_TARGETS
    atom
    base16
    base32
    base64
    dialstring
    path
    uuid
    version
)

foreach(target ${SOLACE_FUZZ_TARGETS})
    add_executable(fuzz_${target} fuzz_${target}.cpp)
    target_link_libraries(fuzz_${target} PRIVATE ${PROJECT_NAME})
    target_link_options(fuzz_${target} PRIVATE -fsanitize=fuzzer)
endforeach()
