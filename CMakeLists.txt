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
        if(APPLE)
            target_link_libraries(fsemu_gui PRIVATE
                "-framework CoreText"
                "-framework CoreFoundation")
        endif()

        target_compile_options(fsemu_gui PRIVATE
            $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
            $<$<CXX_COMPILER_ID:MSVC>:/W4>
        )

        set(FSEMU_UI_FONT "${CMAKE_SOURCE_DIR}/assets/fonts/GillSans.ttc")
        if(NOT EXISTS "${FSEMU_UI_FONT}" AND APPLE)
            set(FSEMU_SYSTEM_GILL "/System/Library/Fonts/Supplemental/GillSans.ttc")
            if(EXISTS "${FSEMU_SYSTEM_GILL}")
                set(FSEMU_UI_FONT "${FSEMU_SYSTEM_GILL}")
            endif()
        endif()
        if(EXISTS "${FSEMU_UI_FONT}")
            if(APPLE)
                set_source_files_properties(${FSEMU_UI_FONT} PROPERTIES
                    MACOSX_PACKAGE_LOCATION Resources/fonts)
                target_sources(fsemu_gui PRIVATE ${FSEMU_UI_FONT})
            endif()
            add_custom_command(TARGET fsemu_gui POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                    "$<TARGET_FILE_DIR:fsemu_gui>/assets/fonts"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${FSEMU_UI_FONT}"
                    "$<TARGET_FILE_DIR:fsemu_gui>/assets/fonts/GillSans.ttc"
                COMMENT "Copy GillSans.ttc next to fsemu_gui binary")
        else()
            message(WARNING "UI font not found: GillSans.ttc (place in assets/fonts/)")
        endif()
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
    if(TARGET Catch2::Catch2WithMain)
        target_link_libraries(fs_unit_tests PRIVATE Catch2::Catch2WithMain)
    else()
        target_compile_definitions(fs_unit_tests PRIVATE CATCH_CONFIG_MAIN)
        target_link_libraries(fs_unit_tests PRIVATE Catch2::Catch2)
    endif()

    add_test(NAME fs_unit_tests COMMAND fs_unit_tests)
endif()