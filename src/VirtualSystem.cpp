#include "fsemulator/VirtualSystem.h"

#include "fsemulator/DirectoryEntry.h"
#include "fsemulator/Inode.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <vector>

namespace {
constexpr uint32_t kInvalidInode = std::numeric_limits<uint32_t>::max();

void writeString(std::ostream& out, const std::string& value) {
    uint64_t len = static_cast<uint64_t>(value.size());
    out.write(reinterpret_cast<const char*>(&len), sizeof(len));
    out.write(value.data(), static_cast<std::streamsize>(value.size()));
}

bool readString(std::istream& in, std::string& value) {
    uint64_t len = 0;
    in.read(reinterpret_cast<char*>(&len), sizeof(len));
    if (!in) return false;
    value.assign(static_cast<size_t>(len), '\0');
    in.read(value.data(), static_cast<std::streamsize>(len));
    return static_cast<bool>(in);
}
}

VirtualSystem::VirtualSystem() {
    blockAllocator = new BlockAllocator(1024);
    inodeAllocator = new InodeAllocator(512);
    rootDirectory = new RootDirectory();
    totalBlocks = 1024;
    blockSize = 4096;
    freeBlocks = blockAllocator->countFree();

    superblock.totalBlocks = totalBlocks;
    superblock.blockSizeBytes = blockSize;
    superblock.rootInodeIndex = 0;
    superblock.systemId = id;
    superblock.updateCounters(static_cast<int>(totalBlocks - freeBlocks), 1);
}

VirtualSystem::~VirtualSystem() {
    delete blockAllocator;
    delete inodeAllocator;
    delete rootDirectory;
}

bool VirtualSystem::createNewWithSize(const std::string& path, size_t totalSizeBytes, size_t blockSizeBytes) {
    if (path.empty() || blockSizeBytes == 0) return false;

    filePath = path;

    blockSize = blockSizeBytes;
    totalBlocks = totalSizeBytes / blockSizeBytes;
    if (totalBlocks == 0) totalBlocks = 1;

    std::ofstream image(filePath, std::ios::binary | std::ios::trunc);
    if (!image) return false;
    image.close();

    blockAllocator->setTotalBlocks(totalBlocks);
    inodeAllocator->setTotalInodes(512);
    std::vector<bool> inodeBmp = inodeAllocator->getBitmap();
    if (!inodeBmp.empty()) {
        inodeBmp[0] = false;
        inodeAllocator->restoreBitmap(inodeBmp);
    }
    rootDirectory->reset();

    freeBlocks = blockAllocator->countFree();
    isMounted = true;

    superblock.totalBlocks = totalBlocks;
    superblock.blockSizeBytes = blockSize;
    superblock.rootInodeIndex = 0;
    superblock.systemId = id;
    superblock.updateCounters(static_cast<int>(totalBlocks - freeBlocks),
                              static_cast<int>(rootDirectory->getInodes().size()));
    superblock.setFilePath(metadataPath());

    blockAllocator->setStoragePath(blockBitmapPath());
    inodeAllocator->setStoragePath(inodeBitmapPath());
    return persistState();
    std::cout << "[VirtualSystem] Создан новый образ " << filePath
              << " (" << totalSizeBytes / (1024 * 1024) << " МБ)\n";
    return true;
}

bool VirtualSystem::open(const std::string& path) {
    std::ifstream image(path, std::ios::binary);
    if (!image) return false;
    image.close();

    filePath = path;
    blockAllocator->setStoragePath(blockBitmapPath());
    inodeAllocator->setStoragePath(inodeBitmapPath());
    superblock.setFilePath(metadataPath());
    if (!restoreState()) return false;

    isMounted = true;
    std::cout << "[VirtualSystem] Образ " << path << " открыт\n";
    return true;
}

bool VirtualSystem::close() {
    if (!isMounted) return false;
    if (!persistState()) return false;
    isMounted = false;
    std::cout << "[VirtualSystem] Образ закрыт\n";
    return true;
}

bool VirtualSystem::resize(size_t newTotalSizeBytes) {
    if (!isMounted || blockSize == 0) return false;
    size_t newTotalBlocks = newTotalSizeBytes / blockSize;
    if (newTotalBlocks < (totalBlocks - freeBlocks)) return false;

    std::vector<bool> oldMap = blockAllocator->getBitmap();
    oldMap.resize(newTotalBlocks, true);
    blockAllocator->restoreBitmap(oldMap);
    totalBlocks = newTotalBlocks;
    freeBlocks = blockAllocator->countFree();

    superblock.totalBlocks = totalBlocks;
    superblock.updateCounters(static_cast<int>(totalBlocks - freeBlocks),
                              static_cast<int>(rootDirectory->getInodes().size()));
    return persistState();
}

SystemInfo VirtualSystem::getInfo() const {
    SystemInfo info;
    info.id = id;
    info.filePath = filePath;
    info.isMounted = isMounted;
    info.totalBlocks = totalBlocks;
    info.blockSize = blockSize;
    info.freeBlocks = freeBlocks;
    info.usedBlocks = totalBlocks - freeBlocks;
    info.inodeCount = rootDirectory->getInodes().size();
    info.currentDirectory = rootDirectory->currentPath();
    return info;
}

bool VirtualSystem::createFile(const std::string& path) {
    if (!isMounted || path.empty()) return false;
    int inodeIdx = inodeAllocator->allocateIndex();
    if (inodeIdx < 0) return false;
    std::string abs = absolutePath(path);
    std::string parent = parentPath(abs);
    std::string name = baseName(abs);
    if (name.empty()) return false;

    std::string previous = rootDirectory->currentPath();
    if (!rootDirectory->changeDirectory(parent)) return false;
    bool ok = rootDirectory->createFileWithInode(name, static_cast<uint32_t>(inodeIdx));
    rootDirectory->changeDirectory(previous);
    if (!ok) {
        inodeAllocator->freeIndex(inodeIdx);
        return false;
    }
    superblock.updateCounters(static_cast<int>(totalBlocks - freeBlocks),
                              static_cast<int>(rootDirectory->getInodes().size()));
    persistState();
    return true;
}

bool VirtualSystem::remove(const std::string& path) {
    if (!isMounted || path.empty()) return false;

    Inode inode = rootDirectory->findGet(path);
    if (inode.inodeNumber < 0) return false;

    bool ok = rootDirectory->removeByPath(path);
    if (!ok) return false;

    inodeAllocator->freeIndex(inode.inodeNumber);
    superblock.updateCounters(static_cast<int>(totalBlocks - freeBlocks),
                              static_cast<int>(rootDirectory->getInodes().size()));
    persistState();
    return true;
}

std::vector<std::string> VirtualSystem::list(const std::string& path) const {
    if (!isMounted) return {};
    return rootDirectory->listAtPath(path.empty() ? "." : path);
}

bool VirtualSystem::createDirectory(const std::string& path) {
    if (!isMounted || path.empty()) return false;
    int inodeIdx = inodeAllocator->allocateIndex();
    if (inodeIdx < 0) return false;

    std::string abs = absolutePath(path);
    std::string parent = parentPath(abs);
    std::string name = baseName(abs);
    if (name.empty()) {
        inodeAllocator->freeIndex(inodeIdx);
        return false;
    }

    std::string previous = rootDirectory->currentPath();
    if (!rootDirectory->changeDirectory(parent)) {
        inodeAllocator->freeIndex(inodeIdx);
        return false;
    }
    bool ok = rootDirectory->createFolderWithInode(name, static_cast<uint32_t>(inodeIdx));
    rootDirectory->changeDirectory(previous);
    if (!ok) {
        inodeAllocator->freeIndex(inodeIdx);
        return false;
    }
    superblock.updateCounters(static_cast<int>(totalBlocks - freeBlocks),
                              static_cast<int>(rootDirectory->getInodes().size()));
    persistState();
    std::cout << "[VirtualSystem] Создана директория: " << name << "\n";
    return true;
}

bool VirtualSystem::navigate(const std::string& path) {
    if (!isMounted) return false;
    bool ok = rootDirectory->changeDirectory(path);
    if (ok) persistState();
    return ok;
}

std::string VirtualSystem::baseName(const std::string& path) const {
    if (path.empty()) return {};
    size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) return path;
    if (pos + 1 >= path.size()) return {};
    return path.substr(pos + 1);
}

std::string VirtualSystem::normalizePath(const std::string& path) const {
    std::string result = path;
    std::replace(result.begin(), result.end(), '\\', '/');
    return result;
}

std::string VirtualSystem::absolutePath(const std::string& path) const {
    std::string normalized = normalizePath(path);
    if (!normalized.empty() && normalized[0] == '/') return normalized;
    std::string cwd = rootDirectory->currentPath();
    if (cwd == "/") return "/" + normalized;
    return cwd + "/" + normalized;
}

std::string VirtualSystem::parentPath(const std::string& path) const {
    std::string normalized = normalizePath(path);
    size_t slash = normalized.find_last_of('/');
    if (slash == std::string::npos) return ".";
    if (slash == 0) return "/";
    return normalized.substr(0, slash);
}

std::string VirtualSystem::metadataPath() const {
    return filePath + ".super";
}

std::string VirtualSystem::blockBitmapPath() const {
    return filePath + ".blkmap";
}

std::string VirtualSystem::inodeBitmapPath() const {
    return filePath + ".inomap";
}

std::string VirtualSystem::treePath() const {
    return filePath + ".tree";
}

bool VirtualSystem::persistState() const {
    if (filePath.empty()) return false;

    if (!superblock.save(metadataPath())) return false;
    if (!blockAllocator->saveBitmap()) return false;
    if (!inodeAllocator->saveBitmap()) return false;

    std::ofstream out(treePath(), std::ios::binary | std::ios::trunc);
    if (!out) return false;

    writeString(out, rootDirectory->currentPath());

    const auto& inodes = rootDirectory->getInodes();
    uint64_t inodeCount = static_cast<uint64_t>(inodes.size());
    out.write(reinterpret_cast<const char*>(&inodeCount), sizeof(inodeCount));
    for (const auto& [inodeId, inode] : inodes) {
        out.write(reinterpret_cast<const char*>(&inodeId), sizeof(inodeId));
        out.write(reinterpret_cast<const char*>(&inode.inodeNumber), sizeof(inode.inodeNumber));
        out.write(reinterpret_cast<const char*>(&inode.sizeBytes), sizeof(inode.sizeBytes));
        writeString(out, inode.fileType);
        writeString(out, inode.createdAt);
        writeString(out, inode.modifiedAt);
        writeString(out, inode.directBlocks);
        writeString(out, inode.indirectBlocks);
        writeString(out, inode.systemId);
    }

    const auto& dirs = rootDirectory->getDirectories();
    uint64_t dirCount = static_cast<uint64_t>(dirs.size());
    out.write(reinterpret_cast<const char*>(&dirCount), sizeof(dirCount));
    for (const auto& [dirId, entries] : dirs) {
        out.write(reinterpret_cast<const char*>(&dirId), sizeof(dirId));
        uint64_t entryCount = static_cast<uint64_t>(entries.size());
        out.write(reinterpret_cast<const char*>(&entryCount), sizeof(entryCount));
        for (const auto& entry : entries) {
            writeString(out, entry.name);
            out.write(reinterpret_cast<const char*>(&entry.inodeNumber), sizeof(entry.inodeNumber));
            writeString(out, entry.id);
            writeString(out, entry.systemId);
            writeString(out, entry.parentInodeId);
        }
    }

    const auto& files = rootDirectory->getFileData();
    uint64_t fileCount = static_cast<uint64_t>(files.size());
    out.write(reinterpret_cast<const char*>(&fileCount), sizeof(fileCount));
    for (const auto& [inodeId, bytes] : files) {
        out.write(reinterpret_cast<const char*>(&inodeId), sizeof(inodeId));
        uint64_t dataSize = static_cast<uint64_t>(bytes.size());
        out.write(reinterpret_cast<const char*>(&dataSize), sizeof(dataSize));
        if (!bytes.empty()) {
            out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        }
    }

    const auto& parents = rootDirectory->getParents();
    uint64_t parentCount = static_cast<uint64_t>(parents.size());
    out.write(reinterpret_cast<const char*>(&parentCount), sizeof(parentCount));
    for (const auto& [inodeId, parent] : parents) {
        out.write(reinterpret_cast<const char*>(&inodeId), sizeof(inodeId));
        out.write(reinterpret_cast<const char*>(&parent), sizeof(parent));
    }

    return static_cast<bool>(out);
}

bool VirtualSystem::restoreState() {
    if (!superblock.load(metadataPath())) return false;
    if (!blockAllocator->loadBitmap()) return false;
    if (!inodeAllocator->loadBitmap()) return false;

    std::ifstream in(treePath(), std::ios::binary);
    if (!in) return false;

    std::string cwd;
    if (!readString(in, cwd)) return false;

    std::unordered_map<uint32_t, Inode> inodes;
    std::unordered_map<uint32_t, std::vector<DirectoryEntry>> directories;
    std::unordered_map<uint32_t, std::vector<uint8_t>> fileData;
    std::unordered_map<uint32_t, uint32_t> parents;

    uint64_t inodeCount = 0;
    in.read(reinterpret_cast<char*>(&inodeCount), sizeof(inodeCount));
    for (uint64_t i = 0; i < inodeCount; ++i) {
        uint32_t inodeId = 0;
        Inode inode;
        in.read(reinterpret_cast<char*>(&inodeId), sizeof(inodeId));
        in.read(reinterpret_cast<char*>(&inode.inodeNumber), sizeof(inode.inodeNumber));
        in.read(reinterpret_cast<char*>(&inode.sizeBytes), sizeof(inode.sizeBytes));
        if (!readString(in, inode.fileType)) return false;
        if (!readString(in, inode.createdAt)) return false;
        if (!readString(in, inode.modifiedAt)) return false;
        if (!readString(in, inode.directBlocks)) return false;
        if (!readString(in, inode.indirectBlocks)) return false;
        if (!readString(in, inode.systemId)) return false;
        inodes[inodeId] = inode;
    }

    uint64_t dirCount = 0;
    in.read(reinterpret_cast<char*>(&dirCount), sizeof(dirCount));
    for (uint64_t i = 0; i < dirCount; ++i) {
        uint32_t dirId = 0;
        uint64_t entryCount = 0;
        in.read(reinterpret_cast<char*>(&dirId), sizeof(dirId));
        in.read(reinterpret_cast<char*>(&entryCount), sizeof(entryCount));
        std::vector<DirectoryEntry> entries;
        for (uint64_t e = 0; e < entryCount; ++e) {
            std::string name;
            int inodeNumber = 0;
            std::string entryId;
            std::string systemId;
            std::string parentInodeId;
            if (!readString(in, name)) return false;
            in.read(reinterpret_cast<char*>(&inodeNumber), sizeof(inodeNumber));
            if (!readString(in, entryId)) return false;
            if (!readString(in, systemId)) return false;
            if (!readString(in, parentInodeId)) return false;
            DirectoryEntry entry(name, static_cast<uint32_t>(inodeNumber), systemId, parentInodeId);
            entry.inodeNumber = inodeNumber;
            entry.id = entryId;
            entries.emplace_back(entry);
        }
        directories[dirId] = entries;
    }

    uint64_t fileCount = 0;
    in.read(reinterpret_cast<char*>(&fileCount), sizeof(fileCount));
    for (uint64_t i = 0; i < fileCount; ++i) {
        uint32_t inodeId = 0;
        uint64_t dataSize = 0;
        in.read(reinterpret_cast<char*>(&inodeId), sizeof(inodeId));
        in.read(reinterpret_cast<char*>(&dataSize), sizeof(dataSize));
        std::vector<uint8_t> data(static_cast<size_t>(dataSize));
        if (dataSize > 0) {
            in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(dataSize));
        }
        fileData[inodeId] = data;
    }

    uint64_t parentCount = 0;
    in.read(reinterpret_cast<char*>(&parentCount), sizeof(parentCount));
    for (uint64_t i = 0; i < parentCount; ++i) {
        uint32_t inodeId = 0;
        uint32_t parent = 0;
        in.read(reinterpret_cast<char*>(&inodeId), sizeof(inodeId));
        in.read(reinterpret_cast<char*>(&parent), sizeof(parent));
        parents[inodeId] = parent;
    }
    if (!in) return false;

    rootDirectory->restoreState(inodes, directories, fileData, parents, 0);
    rootDirectory->changeDirectory(cwd.empty() ? "/" : cwd);

    totalBlocks = superblock.totalBlocks;
    blockSize = superblock.blockSizeBytes;
    freeBlocks = blockAllocator->countFree();
    isMounted = true;
    return true;
}

RootDirectory& VirtualSystem::getRootDirectory() {
    return *rootDirectory;
}

const RootDirectory& VirtualSystem::getRootDirectory() const {
    return *rootDirectory;
}

void VirtualSystem::printInfo() const {
    SystemInfo info = getInfo();
    std::cout << "[VirtualSystem] id=" << info.id
              << " mounted=" << (info.isMounted ? "yes" : "no")
              << " filePath=" << info.filePath
              << " blocks=" << info.totalBlocks
              << " freeBlocks=" << info.freeBlocks
              << " cwd=" << info.currentDirectory << "\n";
}