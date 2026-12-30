cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Use an out-of-source build: cmake -S . -B build/native")
endif()

project(fe6re_native LANGUAGES C)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "The native target requires a 64-bit toolchain")
endif()

# Compile shared sources before the native entry point and devices are available.
add_library(fe6_native_core OBJECT
    src/Common/sys/proc.c
    src/Common/sys/input.c
    src/Common/sys/random.c
    src/Common/klib/math.c
    gameinfo/chapterinfo/event_scripts/chapter1.c
    gameinfo/misc/pinfo.c
    gameinfo/misc/support_info.c
)

target_compile_features(fe6_native_core PRIVATE c_std_11)
target_compile_definitions(fe6_native_core PRIVATE CONFIG_PLATFORM_NATIVE=1)
target_include_directories(fe6_native_core PRIVATE include include/hacks .)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(fe6_native_core PRIVATE
        -Wall -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast
    )
endif()
