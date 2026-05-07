#pragma once

#include <cstddef>
#include <string>
#include <vector>

class InodeAllocator {
private:
    std::string id = "inode-allocator";
    size_t totalInodes = 0;
    size_t freeInodes = 0;
    std::string inodeBitmap;
    std::string systemId = "virtual-system";
    std::vector<bool> inodeFlags;
    std::string storagePath;

public:
    explicit InodeAllocator(size_t total = 0);

    int allocateIndex();
    bool freeIndex(int number);
    bool isUsed(int number) const;
    bool saveBitmap() const;

    void setStoragePath(const std::string& path);
    void setTotalInodes(size_t total);
    bool loadBitmap();

    size_t countFree() const;
    const std::vector<bool>& getBitmap() const;
    void restoreBitmap(const std::vector<bool>& bitmap);
};
