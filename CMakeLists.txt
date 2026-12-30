cmake_minimum_required(VERSION 3.25)
project(g5wIC)
set(CMAKE_CXX_STANDARD 20)

include(FetchContent)

# Downloads LZ4 1.10.0 and builds it as a static library.
# This version is byte-accurate for most headunit files, so it should not be updated.
# LZ4_BUILD_CLI OFF skips the lz4 command line program
set(LZ4_BUILD_CLI OFF CACHE BOOL "Build lz4 program" FORCE)
FetchContent_Declare(lz4
    URL https://github.com/lz4/lz4/releases/download/v1.10.0/lz4-1.10.0.tar.gz
    URL_HASH SHA256=537512904744b35e232912055ccf8ec66d768639ff3abe5788d90d792ec5f48b
    SOURCE_SUBDIR build/cmake
)
FetchContent_MakeAvailable(lz4)

# Downloads the ASTC encoder from Arm and builds only its library for the current CPU.
# It also contains stb_image, which reads & writes the PNG files.
set(ASTCENC_CLI OFF CACHE BOOL "Build astcenc program" FORCE)
set(ASTCENC_UNIVERSAL_BUILD OFF CACHE BOOL "Build for multiple CPU types" FORCE)
FetchContent_Declare(astcenc
    URL https://github.com/ARM-software/astc-encoder/archive/refs/tags/5.7.1.tar.gz
    URL_HASH SHA256=37ff3928c4c156fb3ac0d1adb5df144ff9c5cdbc8a8e1ffeb20229cc7f35c767
    SYSTEM
)
FetchContent_MakeAvailable(astcenc)
# Without optimization the encoder takes about half a minute per image.
target_compile_options(astcenc-native-static PRIVATE -O2)

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(g5wIC ${SOURCES})
target_link_libraries(g5wIC PRIVATE lz4_static astcenc-native-static)
