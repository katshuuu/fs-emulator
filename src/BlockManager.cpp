#include "fsemulator/BlockManager.h"
#include <fstream>
#include <iostream>
#include <algorithm>

BlockManager::BlockManager(size_t total) : totalBlocks(total) {
    freeMap.assign(total, true);
}

uint32_t BlockManager::allocateBlock() {
    for (size_t i = 0; i < totalBlocks; ++i) {
        if (freeMap[i]) {
            freeMap[i] = false;
            return static_cast<uint32_t>(i);
        }
    }
    return UINT32_MAX;
}

void BlockManager::freeBlock(uint32_t block) {
    if (block < totalBlocks) freeMap[block] = true;
}

bool BlockManager::isFree(uint32_t block) const {
    return block < totalBlocks && freeMap[block];
}

size_t BlockManager::countFree() const {
    return std::count(freeMap.begin(), freeMap.end(), true);
}

const std::vector<bool>& BlockManager::getBitmap() const { return freeMap; }

void BlockManager::restoreBitmap(const std::vector<bool>& bmp) { freeMap = bmp; }

bool BlockManager::save(const std::string& filename) {
    std::ofstream f(filename, std::ios::binary | std::ios::app);
    if (!f) return false;
    for (bool b : freeMap) f.put(b ? '1' : '0');
    std::cout << "[BlockManager] Битовая карта сохранена\n";
    return true;
}