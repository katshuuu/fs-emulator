#pragma once
#include <vector>
#include <cstdint>
#include <string>

class BlockManager {
private:
    std::vector<bool> freeMap;
    size_t totalBlocks;

public:
    BlockManager(size_t totalBlocks);
    uint32_t allocateBlock();
    void freeBlock(uint32_t block);
    bool isFree(uint32_t block) const;
    size_t countFree() const;
    const std::vector<bool>& getBitmap() const;
    void restoreBitmap(const std::vector<bool>& bmp);
    bool save(const std::string& filename);
};