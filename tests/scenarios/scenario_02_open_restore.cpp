#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <iostream>
#include <set>
#include <string>

int main() {
    const std::string disk = fs_test::unique_path_in_temp("sc02");
    fs_test::cleanup_disk_family(disk);

    VirtualSystem vfs;
    if (!vfs.createNewWithSize(disk, 64 * 4096, 4096)) {
        std::cerr << "sc02: create failed\n";
        return 1;
    }
    if (!vfs.createDirectory("persisted_a") || !vfs.createDirectory("persisted_b")) {
        std::cerr << "sc02: mkdir failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    if (!vfs.close()) {
        std::cerr << "sc02: close failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }

    VirtualSystem again;
    if (!again.open(disk)) {
        std::cerr << "sc02: reopen failed\n";
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    auto names = again.list("/");
    std::set<std::string> s(names.begin(), names.end());
    bool okA = s.count("persisted_a/") || s.count("persisted_a");
    bool okB = s.count("persisted_b/") || s.count("persisted_b");
    if (!okA || !okB) {
        std::cerr << "sc02: restored listing incomplete\n";
        again.close();
        fs_test::cleanup_disk_family(disk);
        return 1;
    }
    again.close();
    fs_test::cleanup_disk_family(disk);
    std::cout << "scenario 02 OK\n";
    return 0;
}
