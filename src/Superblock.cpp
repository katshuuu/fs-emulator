#include "fsemulator/Superblock.h"
#include <fstream>
#include <iostream>

namespace {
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

bool Superblock::save() const {
    if (filePath.empty()) return false;
    return save(filePath);
}

bool Superblock::load() {
    if (filePath.empty()) return false;
    return load(filePath);
}

bool Superblock::save(const std::string& filename) const {
    std::ofstream out(filename, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    writeString(out, id);
    out.write(reinterpret_cast<const char*>(&version), sizeof(version));
    out.write(reinterpret_cast<const char*>(&totalBlocks), sizeof(totalBlocks));
    out.write(reinterpret_cast<const char*>(&usedBlocks), sizeof(usedBlocks));
    out.write(reinterpret_cast<const char*>(&inodeCount), sizeof(inodeCount));
    out.write(reinterpret_cast<const char*>(&blockSizeBytes), sizeof(blockSizeBytes));
    out.write(reinterpret_cast<const char*>(&rootInodeIndex), sizeof(rootInodeIndex));
    writeString(out, systemId);
    return static_cast<bool>(out);
}

bool Superblock::load(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);
    if (!in) return false;

    if (!readString(in, id)) return false;
    in.read(reinterpret_cast<char*>(&version), sizeof(version));
    in.read(reinterpret_cast<char*>(&totalBlocks), sizeof(totalBlocks));
    in.read(reinterpret_cast<char*>(&usedBlocks), sizeof(usedBlocks));
    in.read(reinterpret_cast<char*>(&inodeCount), sizeof(inodeCount));
    in.read(reinterpret_cast<char*>(&blockSizeBytes), sizeof(blockSizeBytes));
    in.read(reinterpret_cast<char*>(&rootInodeIndex), sizeof(rootInodeIndex));
    if (!readString(in, systemId)) return false;
    return static_cast<bool>(in);
}

void Superblock::updateCounters(int used, int inodes) {
    usedBlocks = used < 0 ? 0 : static_cast<size_t>(used);
    inodeCount = inodes < 0 ? 0 : static_cast<size_t>(inodes);
}

int Superblock::getRoot() const {
    return rootInodeIndex;
}

void Superblock::setFilePath(const std::string& filename) {
    filePath = filename;
}

void Superblock::print() const {
    std::cout << "[Superblock] version=" << version
              << " totalBlocks=" << totalBlocks
              << " usedBlocks=" << usedBlocks
              << " inodeCount=" << inodeCount
              << " blockSizeBytes=" << blockSizeBytes
              << " rootInodeIndex=" << rootInodeIndex << "\n";
}