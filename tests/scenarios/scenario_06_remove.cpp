#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <algorithm>
#include <iostream>
#include <string>

int main() {
    const std::string disk = fs_test::unique_path_in_temp("sc06");
    fs_test::cleanup_disk_family(disk);

    VirtualSystem vfs;
    if (!vfs.createNewWithSize(disk, 64 * 4096, 4096)) {
        std::cerr << "sc06: create failed\n";
        return 1;
    }
    if (!vfs.createFile("tmp.txt") || !vfs.createDirectory("empty_box")) {
        std::cerr << "sc06: setup failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.remove("tmp.txt")) {
        std::cerr << "sc06: remove file failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    auto afterFile = vfs.list("/");
    if (std::find(afterFile.begin(), afterFile.end(), "tmp.txt") != afterFile.end()) {
        std::cerr << "sc06: file still listed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.remove("empty_box")) {
        std::cerr << "sc06: remove dir failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    vfs.close();
    fs_test::cleanup_disk_family(disk);
    std::cout << "scenario 06 OK\n";
    return 0;
}
