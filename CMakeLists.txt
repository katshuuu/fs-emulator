cmake_minimum_required(VERSION 3.14)

project(FS-Emulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(FSEMU_CORE_SOURCES
    src/VirtualSystem.cpp
    src/Superblock.cpp
    src/RootDirectory.cpp
    src/BlockAllocator.cpp
    src/InodeAllocator.cpp
    src/BlockManager.cpp
    src/InodeManager.cpp
    src/Command.cpp
    src/MkdirCommand.cpp
)

add_library(fs_emulator_core STATIC ${FSEMU_CORE_SOURCES})
target_include_directories(fs_emulator_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(fs_emulator_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

add_executable(fsemu src/main.cpp)
target_link_libraries(fsemu PRIVATE fs_emulator_core)
target_compile_options(fsemu PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

if(APPLE OR UNIX)
    find_package(FLTK REQUIRED)

    if(APPLE)
        add_executable(fsemu_gui MACOSX_BUNDLE
            src/gui_main_fltk.cpp
        )
    else()
        add_executable(fsemu_gui
            src/gui_main_fltk.cpp
        )
    endif()

    target_link_libraries(fsemu_gui PRIVATE fs_emulator_core ${FLTK_LIBRARIES})
    target_include_directories(fsemu_gui PRIVATE include ${FLTK_INCLUDE_DIR})

    target_compile_options(fsemu_gui PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
    )
endif()

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_subdirectory(tests)
endif()
