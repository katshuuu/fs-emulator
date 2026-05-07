#include "fsemulator/InodeAllocator.h"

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

InodeAllocator::InodeAllocator(size_t total) {
    setTotalInodes(total);
}

int InodeAllocator::allocateIndex() {
    for (size_t i = 0; i < inodeFlags.size(); ++i) {
        if (inodeFlags[i]) {
            inodeFlags[i] = false;
            if (freeInodes > 0) --freeInodes;
            inodeBitmap = encodeBitmap(inodeFlags);
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool InodeAllocator::freeIndex(int number) {
    if (number < 0 || static_cast<size_t>(number) >= inodeFlags.size()) return false;
    if (inodeFlags[static_cast<size_t>(number)]) return false;

    inodeFlags[static_cast<size_t>(number)] = true;
    ++freeInodes;
    inodeBitmap = encodeBitmap(inodeFlags);
    return true;
}

bool InodeAllocator::isUsed(int number) const {
    if (number < 0 || static_cast<size_t>(number) >= inodeFlags.size()) return false;
    return !inodeFlags[static_cast<size_t>(number)];
}

bool InodeAllocator::saveBitmap() const {
    if (storagePath.empty()) return false;
    std::ofstream out(storagePath, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    uint64_t total = static_cast<uint64_t>(totalInodes);
    out.write(reinterpret_cast<const char*>(&total), sizeof(total));
    for (bool b : inodeFlags) {
        uint8_t bit = b ? 1 : 0;
        out.write(reinterpret_cast<const char*>(&bit), sizeof(bit));
    }
    return static_cast<bool>(out);
}

void InodeAllocator::setStoragePath(const std::string& path) {
    storagePath = path;
}

void InodeAllocator::setTotalInodes(size_t total) {
    totalInodes = total;
    freeInodes = total;
    inodeFlags.assign(total, true);
    inodeBitmap = encodeBitmap(inodeFlags);
}

bool InodeAllocator::loadBitmap() {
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

size_t InodeAllocator::countFree() const {
    return freeInodes;
}

const std::vector<bool>& InodeAllocator::getBitmap() const {
    return inodeFlags;
}

void InodeAllocator::restoreBitmap(const std::vector<bool>& bitmap) {
    inodeFlags = bitmap;
    totalInodes = inodeFlags.size();
    freeInodes = static_cast<size_t>(std::count(inodeFlags.begin(), inodeFlags.end(), true));
    inodeBitmap = encodeBitmap(inodeFlags);
}
