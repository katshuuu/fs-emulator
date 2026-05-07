#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class BlockAllocator {
private:
    std::string id = "block-allocator";
    size_t totalBlocks = 0;
    size_t freeBlocks = 0;
    std::string freeBlockBitmap;
    std::string systemId = "virtual-system";
    std::vector<bool> freeBlockFlags;
    std::string storagePath;

public:
    explicit BlockAllocator(size_t total = 0);

    int allocateBlock();
    bool freeBlock(int number);
    bool isBlockFree(int number) const;
    size_t countFree() const;
    bool saveBitmap() const;

    void setStoragePath(const std::string& path);
    void setTotalBlocks(size_t total);
    bool loadBitmap();

    const std::vector<bool>& getBitmap() const;
    void restoreBitmap(const std::vector<bool>& bmp);
};
