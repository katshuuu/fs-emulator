#pragma once
#include "fsemulator/BlockAllocator.h"
#include "fsemulator/InodeAllocator.h"
#include "fsemulator/RootDirectory.h"
#include "fsemulator/Superblock.h"
#include "fsemulator/SystemInfo.h"
#include <cstddef>
#include <string>
#include <vector>

class VirtualSystem {
private:
    std::string id = "virtual-system";
    std::string filePath;
    bool isMounted = false;
    size_t totalBlocks = 0;
    size_t blockSize = 4096;
    size_t freeBlocks = 0;

    Superblock superblock;
    BlockAllocator* blockAllocator = nullptr;
    InodeAllocator* inodeAllocator = nullptr;
    RootDirectory* rootDirectory = nullptr;

    bool persistState() const;
    bool restoreState();
    std::string metadataPath() const;
    std::string blockBitmapPath() const;
    std::string inodeBitmapPath() const;
    std::string treePath() const;
    std::string normalizePath(const std::string& path) const;
    std::string absolutePath(const std::string& path) const;
    std::string parentPath(const std::string& path) const;
    std::string baseName(const std::string& path) const;

public:
    VirtualSystem();
    ~VirtualSystem();

    // UML-first API
    bool createNewWithSize(const std::string& path, size_t totalSizeBytes, size_t blockSizeBytes);
    bool open(const std::string& path);
    bool close();
    bool resize(size_t newTotalSizeBytes);
    SystemInfo getInfo() const;

    bool createFile(const std::string& path);
    bool createDirectory(const std::string& path);
    bool remove(const std::string& path);
    std::vector<std::string> list(const std::string& path) const;
    bool navigate(const std::string& path);

    RootDirectory& getRootDirectory();
    const RootDirectory& getRootDirectory() const;

    void printInfo() const;
};