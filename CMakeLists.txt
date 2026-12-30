cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Use an out-of-source build: cmake -S . -B build/native")
endif()

project(fe6re_native LANGUAGES C)

# GCC 15 defaults to C23, where the project's bool typedef is a keyword.
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "The native target requires a 64-bit toolchain")
endif()

# Keep unreferenced chapter data in the archive until the event engine is ready.
add_library(fe6_native_core STATIC
    src/Common/gameflow/game_runtime.c
    src/Common/sys/proc.c
    src/Common/sys/hardware.c
    src/Common/sys/display.c
    src/platform/native/core/video.c
    src/Common/sys/input.c
    src/Common/sys/random.c
    src/Common/klib/math.c
    gameinfo/chapterinfo/event_scripts/chapter1.c
    gameinfo/misc/pinfo.c
    gameinfo/misc/support_info.c
)

target_compile_features(fe6_native_core PUBLIC c_std_11)
target_compile_definitions(fe6_native_core PUBLIC CONFIG_PLATFORM_NATIVE=1)
target_include_directories(fe6_native_core PUBLIC include include/hacks .)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(fe6_native_core PUBLIC
        -Wall -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast
    )
endif()

add_executable(fe6_native src/platform/native/main.c)
target_link_libraries(fe6_native PRIVATE fe6_native_core)
