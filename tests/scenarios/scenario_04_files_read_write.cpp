#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <iostream>
#include <vector>

int main() {
    const std::string disk = fs_test::unique_path_in_temp("sc04");
    fs_test::cleanup_disk_family(disk);

    VirtualSystem vfs;
    if (!vfs.createNewWithSize(disk, 64 * 4096, 4096)) {
        std::cerr << "sc04: create failed\n";
        return 1;
    }
    if (!vfs.createDirectory("data")) {
        std::cerr << "sc04: mkdir failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.createFile("/data/blob.bin")) {
        std::cerr << "sc04: createFile failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    std::vector<uint8_t> payload = {0xDE, 0xAD, 0xBE, 0xEF, 0x00};
    if (!vfs.getRootDirectory().writeFile("/data/blob.bin", payload)) {
        std::cerr << "sc04: write failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    std::vector<uint8_t> roundtrip;
    if (!vfs.getRootDirectory().readFile("/data/blob.bin", roundtrip) || roundtrip != payload) {
        std::cerr << "sc04: read/compare failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    vfs.close();
    fs_test::cleanup_disk_family(disk);
    std::cout << "scenario 04 OK\n";
    return 0;
}
