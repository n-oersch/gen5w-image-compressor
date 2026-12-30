cmake_minimum_required(VERSION 3.24)
project(g5wIC)
set(CMAKE_CXX_STANDARD 20)

# Downloads LZ4 1.10.0 and builds it as a static library with its own CMake file.
# This version is byte-accurate for most headunit files, so it should not be updated.
# LZ4_BUILD_CLI OFF skips the lz4 command line program, only the library is needed.
include(FetchContent)
set(LZ4_BUILD_CLI OFF CACHE BOOL "Build lz4 program" FORCE)
FetchContent_Declare(lz4
    URL https://github.com/lz4/lz4/releases/download/v1.10.0/lz4-1.10.0.tar.gz
    URL_HASH SHA256=537512904744b35e232912055ccf8ec66d768639ff3abe5788d90d792ec5f48b
    SOURCE_SUBDIR build/cmake
)
FetchContent_MakeAvailable(lz4)

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(g5wIC ${SOURCES})
target_link_libraries(g5wIC PRIVATE lz4_static)
