cmake_minimum_required(VERSION 3.10)

project(FS-Emulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(BUILD_GUI "Build FLTK GUI target" ON)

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

add_executable(fsemu
    src/main.cpp
    ${FSEMU_CORE_SOURCES}
)

target_include_directories(fsemu PRIVATE include)

target_compile_options(fsemu PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

if((APPLE OR UNIX) AND BUILD_GUI)
    find_package(FLTK QUIET)

    if(FLTK_FOUND)
        if(APPLE)
            add_executable(fsemu_gui MACOSX_BUNDLE
                src/gui_main_fltk.cpp
                ${FSEMU_CORE_SOURCES}
            )
        else()
            add_executable(fsemu_gui
                src/gui_main_fltk.cpp
                ${FSEMU_CORE_SOURCES}
            )
        endif()

        target_include_directories(fsemu_gui PRIVATE include ${FLTK_INCLUDE_DIR})
        target_link_libraries(fsemu_gui PRIVATE ${FLTK_LIBRARIES})

        target_compile_options(fsemu_gui PRIVATE
            $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
            $<$<CXX_COMPILER_ID:MSVC>:/W4>
        )
    else()
        message(WARNING "FLTK not found: target fsemu_gui will not be built")
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Catch2 CONFIG REQUIRED)

    add_executable(fs_unit_tests
        tests/catch2_data_models.cpp
    )
    target_include_directories(fs_unit_tests PRIVATE include)
    target_link_libraries(fs_unit_tests PRIVATE Catch2::Catch2WithMain)

    add_test(NAME fs_unit_tests COMMAND fs_unit_tests)
endif()