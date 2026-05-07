#pragma once
#include <string>
#include <cstdint>

class Superblock {
public:
    std::string id = "superblock";
    uint32_t version = 1;
    size_t totalBlocks = 0;
    size_t usedBlocks = 0;
    size_t inodeCount = 0;
    size_t blockSizeBytes = 4096;
    int rootInodeIndex = 0;
    std::string systemId = "virtual-system";

    bool save() const;
    bool load();
    bool save(const std::string& filename) const;
    bool load(const std::string& filename);
    void updateCounters(int used, int inodes);
    int getRoot() const;
    void setFilePath(const std::string& filename);
    void print() const;

private:
    std::string filePath;
};