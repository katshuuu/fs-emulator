#pragma once

#include <filesystem>
#include <random>
#include <string>

namespace fs_test {

inline std::string unique_path_in_temp(const std::string& basename) {
    static thread_local std::mt19937_64 rng{std::random_device{}()};
    return (std::filesystem::temp_directory_path() / (basename + "_" + std::to_string(rng()))).string();
}

inline void cleanup_disk_family(const std::string& diskPath) {
    namespace fs = std::filesystem;
    for (const auto& ext : {"", ".super", ".blkmap", ".inomap", ".tree"}) {
        fs::path p = diskPath + ext;
        std::error_code ec;
        fs::remove(p, ec);
    }
}

}  // namespace fs_test
