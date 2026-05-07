#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <iostream>
#include <set>
#include <string>

int main() {
    const std::string disk = fs_test::unique_path_in_temp("sc05");
    fs_test::cleanup_disk_family(disk);

    VirtualSystem vfs;
    if (!vfs.createNewWithSize(disk, 64 * 4096, 4096)) {
        std::cerr << "sc05: create failed\n";
        return 1;
    }
    if (!vfs.createDirectory("dir_one") || !vfs.createDirectory("dir_two") || !vfs.createFile("file_a") ||
        !vfs.createFile("file_b")) {
        std::cerr << "sc05: populate failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    auto L = vfs.list("/");
    std::set<std::string> present(L.begin(), L.end());
    auto hasFile = [&](const char* n) { return present.count(n) > 0; };
    auto hasDir = [&](const char* n) { return present.count(std::string(n) + "/") > 0 || present.count(n) > 0; };
    if (!hasFile("file_a") || !hasFile("file_b") || !hasDir("dir_one") || !hasDir("dir_two")) {
        std::cerr << "sc05: listing incomplete\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    vfs.close();
    fs_test::cleanup_disk_family(disk);
    std::cout << "scenario 05 OK\n";
    return 0;
}
