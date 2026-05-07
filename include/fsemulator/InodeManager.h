#pragma once
#include <vector>
#include <cstdint>
#include <string>

class InodeManager {
private:
    std::vector<bool> inodeMap;
    size_t totalInodes;

public:
    InodeManager(size_t total);
    uint32_t allocateInode();
    void freeInode(uint32_t inode);
    bool isUsed(uint32_t inode) const;
    const std::vector<bool>& getMap() const;
    void restoreMap(const std::vector<bool>& m);
    bool save(const std::string& filename);
};