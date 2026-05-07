#pragma once
#include <cstdint>
#include <string>

struct Inode {
    int inodeNumber = 0;
    std::string fileType = "file";
    uint64_t sizeBytes = 0;
    std::string createdAt;
    std::string modifiedAt;
    std::string directBlocks;
    std::string indirectBlocks;
    std::string systemId;
};