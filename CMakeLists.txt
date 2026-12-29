cmake_minimum_required(VERSION 3.16)
project(ccrypt C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(ZLIB REQUIRED)
find_package(OpenSSL REQUIRED)

add_executable(ccrypt
    src/main.c
    src/cli.c
    src/format.c
    src/compress.c
    src/crypto.c
    src/pipeline.c
    src/io.c
)

target_include_directories(ccrypt PRIVATE src)
target_link_libraries(ccrypt PRIVATE ZLIB::ZLIB OpenSSL::Crypto)

enable_testing()

add_executable(test_roundtrip
    tests/test_roundtrip.c
    src/cli.c
    src/format.c
    src/compress.c
    src/crypto.c
    src/pipeline.c
    src/io.c
)
target_include_directories(test_roundtrip PRIVATE src)
target_link_libraries(test_roundtrip PRIVATE ZLIB::ZLIB OpenSSL::Crypto)
add_test(NAME roundtrip COMMAND test_roundtrip)

add_executable(test_format
    tests/test_format.c
    src/cli.c
    src/format.c
    src/compress.c
    src/crypto.c
    src/pipeline.c
    src/io.c
)
target_include_directories(test_format PRIVATE src)
target_link_libraries(test_format PRIVATE ZLIB::ZLIB OpenSSL::Crypto)
add_test(NAME format COMMAND test_format)
