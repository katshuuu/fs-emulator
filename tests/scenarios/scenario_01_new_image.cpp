#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    const std::string disk = fs_test::unique_path_in_temp("sc01");
    fs_test::cleanup_disk_family(disk);

    VirtualSystem vfs;
    if (!vfs.createNewWithSize(disk, 4 * 4096 * 128, 4096)) {
        std::cerr << "sc01: createNewWithSize failed\n";
        return 1;
    }
    if (!fs::exists(disk) || !fs::exists(disk + ".super")) {
        std::cerr << "sc01: metadata files missing\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    auto i = vfs.getInfo();
    if (!i.isMounted || i.totalBlocks == 0 || i.blockSize == 0) {
        std::cerr << "sc01: invalid SystemInfo after create\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }

    if (!vfs.close()) {
        std::cerr << "sc01: close failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    fs_test::cleanup_disk_family(disk);
    std::cout << "scenario 01 OK\n";
    return 0;
}
