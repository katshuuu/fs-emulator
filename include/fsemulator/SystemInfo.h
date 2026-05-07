#pragma once

#include <cstddef>
#include <string>

struct SystemInfo {
    std::string id;
    std::string filePath;
    bool isMounted = false;
    size_t totalBlocks = 0;
    size_t blockSize = 0;
    size_t freeBlocks = 0;
    size_t usedBlocks = 0;
    size_t inodeCount = 0;
    std::string currentDirectory = "/";
};
