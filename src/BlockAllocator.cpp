#include "fsemulator/BlockAllocator.h"

#include <algorithm>
#include <fstream>

namespace {
std::string encodeBitmap(const std::vector<bool>& flags) {
    std::string out;
    out.reserve(flags.size());
    for (bool b : flags) out.push_back(b ? '1' : '0');
    return out;
}
}

BlockAllocator::BlockAllocator(size_t total) {
    setTotalBlocks(total);
}

int BlockAllocator::allocateBlock() {
    for (size_t i = 0; i < freeBlockFlags.size(); ++i) {
        if (freeBlockFlags[i]) {
            freeBlockFlags[i] = false;
            if (freeBlocks > 0) --freeBlocks;
            freeBlockBitmap = encodeBitmap(freeBlockFlags);
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool BlockAllocator::freeBlock(int number) {
    if (number < 0 || static_cast<size_t>(number) >= freeBlockFlags.size()) return false;
    if (freeBlockFlags[static_cast<size_t>(number)]) return false;

    freeBlockFlags[static_cast<size_t>(number)] = true;
    ++freeBlocks;
    freeBlockBitmap = encodeBitmap(freeBlockFlags);
    return true;
}

bool BlockAllocator::isBlockFree(int number) const {
    if (number < 0 || static_cast<size_t>(number) >= freeBlockFlags.size()) return false;
    return freeBlockFlags[static_cast<size_t>(number)];
}

size_t BlockAllocator::countFree() const {
    return freeBlocks;
}

bool BlockAllocator::saveBitmap() const {
    if (storagePath.empty()) return false;
    std::ofstream out(storagePath, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    uint64_t total = static_cast<uint64_t>(totalBlocks);
    out.write(reinterpret_cast<const char*>(&total), sizeof(total));
    for (bool b : freeBlockFlags) {
        uint8_t bit = b ? 1 : 0;
        out.write(reinterpret_cast<const char*>(&bit), sizeof(bit));
    }
    return static_cast<bool>(out);
}

void BlockAllocator::setStoragePath(const std::string& path) {
    storagePath = path;
}

void BlockAllocator::setTotalBlocks(size_t total) {
    totalBlocks = total;
    freeBlocks = total;
    freeBlockFlags.assign(total, true);
    freeBlockBitmap = encodeBitmap(freeBlockFlags);
}

bool BlockAllocator::loadBitmap() {
    if (storagePath.empty()) return false;
    std::ifstream in(storagePath, std::ios::binary);
    if (!in) return false;

    uint64_t total = 0;
    in.read(reinterpret_cast<char*>(&total), sizeof(total));
    if (!in) return false;

    std::vector<bool> bitmap(static_cast<size_t>(total), true);
    for (size_t i = 0; i < bitmap.size(); ++i) {
        uint8_t bit = 1;
        in.read(reinterpret_cast<char*>(&bit), sizeof(bit));
        if (!in) return false;
        bitmap[i] = bit != 0;
    }
    restoreBitmap(bitmap);
    return true;
}

const std::vector<bool>& BlockAllocator::getBitmap() const {
    return freeBlockFlags;
}

void BlockAllocator::restoreBitmap(const std::vector<bool>& bmp) {
    freeBlockFlags = bmp;
    totalBlocks = freeBlockFlags.size();
    freeBlocks = static_cast<size_t>(std::count(freeBlockFlags.begin(), freeBlockFlags.end(), true));
    freeBlockBitmap = encodeBitmap(freeBlockFlags);
}
