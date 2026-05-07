#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <iostream>

int main() {
    const std::string disk = fs_test::unique_path_in_temp("sc03");
    fs_test::cleanup_disk_family(disk);

    VirtualSystem vfs;
    if (!vfs.createNewWithSize(disk, 64 * 4096, 4096)) {
        std::cerr << "sc03: create failed\n";
        return 1;
    }
    if (!vfs.createDirectory("work") || !vfs.navigate("work")) {
        std::cerr << "sc03: enter work failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.createDirectory("inner")) {
        std::cerr << "sc03: nested mkdir failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.navigate("inner") || vfs.getInfo().currentDirectory != "/work/inner") {
        std::cerr << "sc03: cwd mismatch\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.navigate("..") || vfs.getInfo().currentDirectory != "/work") {
        std::cerr << "sc03: parent navigation failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.navigate("..") || vfs.getInfo().currentDirectory != "/") {
        std::cerr << "sc03: return to root failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    vfs.close();
    fs_test::cleanup_disk_family(disk);
    std::cout << "scenario 03 OK\n";
    return 0;
}
