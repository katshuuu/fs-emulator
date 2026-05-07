#include "fsemulator/InodeManager.h"
#include <fstream>
#include <iostream>
#include <algorithm>

InodeManager::InodeManager(size_t total) : totalInodes(total) {
    inodeMap.assign(total, true);
}

uint32_t InodeManager::allocateInode() {
    for (size_t i = 0; i < totalInodes; ++i) {
        if (inodeMap[i]) {
            inodeMap[i] = false;
            return static_cast<uint32_t>(i);
        }
    }
    return UINT32_MAX;
}

void InodeManager::freeInode(uint32_t inode) {
    if (inode < totalInodes) inodeMap[inode] = true;
}

bool InodeManager::isUsed(uint32_t inode) const {
    return inode < totalInodes && !inodeMap[inode];
}

const std::vector<bool>& InodeManager::getMap() const { return inodeMap; }

void InodeManager::restoreMap(const std::vector<bool>& m) {
    inodeMap = m;
    totalInodes = inodeMap.size();
}

bool InodeManager::save(const std::string& filename) {
    std::ofstream f(filename, std::ios::binary | std::ios::app);
    if (!f) return false;
    for (bool b : inodeMap) f.put(b ? '1' : '0');
    std::cout << "[InodeManager] Карта inode сохранена\n";
    return true;
}