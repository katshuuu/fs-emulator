#pragma once
#include <string>
#include <cstdint>

struct DirectoryEntry {
    std::string id;
    std::string name;
    int inodeNumber = 0;
    std::string systemId;
    std::string parentInodeId;

    DirectoryEntry(const std::string& n = "", uint32_t inode = 0,
                   const std::string& sysId = "virtual-system",
                   const std::string& parent = "0")
        : id(n + "#" + std::to_string(inode)),
          name(n),
          inodeNumber(static_cast<int>(inode)),
          systemId(sysId),
          parentInodeId(parent) {}
};