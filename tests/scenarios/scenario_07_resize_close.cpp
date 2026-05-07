#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <iostream>

int main() {
    const std::string disk = fs_test::unique_path_in_temp("sc07");
    fs_test::cleanup_disk_family(disk);

    VirtualSystem vfs;
    if (!vfs.createNewWithSize(disk, 4096 * 40, 4096)) {
        std::cerr << "sc07: create failed\n";
        return 1;
    }
    size_t before = vfs.getInfo().totalBlocks;
    if (!vfs.resize(4096 * 200)) {
        std::cerr << "sc07: resize failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (vfs.getInfo().totalBlocks <= before) {
        std::cerr << "sc07: expected growth\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.close()) {
        std::cerr << "sc07: close failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }

    VirtualSystem v2;
    if (!v2.open(disk)) {
        std::cerr << "sc07: reopen failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (v2.getInfo().totalBlocks <= before) {
        std::cerr << "sc07: persisted size too small\n";
        v2.close();
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    v2.close();
    fs_test::cleanup_disk_family(disk);
    std::cout << "scenario 07 OK\n";
    return 0;
}
