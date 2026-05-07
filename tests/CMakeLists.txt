add_executable(fs_unit_tests
    gtest_block_allocator.cpp
    gtest_inode_allocator.cpp
    gtest_superblock.cpp
    gtest_root_directory.cpp
    gtest_block_manager.cpp
    gtest_inode_manager.cpp
    gtest_virtual_system.cpp
    gtest_mkdir_command.cpp
    gtest_command_contract.cpp
    gtest_data_models.cpp
)
target_link_libraries(fs_unit_tests PRIVATE fs_emulator_core GTest::gtest_main)
target_include_directories(fs_unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(fs_unit_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
)

include(GoogleTest)
gtest_discover_tests(fs_unit_tests)

set(FSEMU_SCENARIO_SOURCES
    scenarios/scenario_01_new_image.cpp
    scenarios/scenario_02_open_restore.cpp
    scenarios/scenario_03_mkdir_navigate.cpp
    scenarios/scenario_04_files_read_write.cpp
    scenarios/scenario_05_list_directory.cpp
    scenarios/scenario_06_remove.cpp
    scenarios/scenario_07_resize_close.cpp
)

foreach(src ${FSEMU_SCENARIO_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_executable(${name} ${src})
    target_link_libraries(${name} PRIVATE fs_emulator_core)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
    )
endforeach()
