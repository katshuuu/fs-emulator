#pragma once

#include "fsemulator/DirectoryEntry.h"
#include "fsemulator/Inode.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class RootDirectory {
private:
    std::string id = "root-directory";
    uint32_t rootInodeId = 0;
    std::string systemId = "virtual-system";
    uint32_t currentDir = 0;
    std::unordered_map<uint32_t, Inode> inodes;
    std::unordered_map<uint32_t, std::vector<DirectoryEntry>> directories;
    std::unordered_map<uint32_t, std::vector<uint8_t>> fileData;
    std::unordered_map<uint32_t, uint32_t> parentDir;

    uint32_t resolvePathToInode(const std::string& path, bool fromCurrent) const;
    uint32_t resolveDirectory(const std::string& path, bool fromCurrent) const;
    std::string normalize(const std::string& path) const;
    std::vector<std::string> split(const std::string& path) const;
    std::string parentPathOf(const std::string& path) const;
    std::string baseNameOf(const std::string& path) const;
    bool nameExists(uint32_t dirId, const std::string& name) const;

public:
    RootDirectory();

    void reset();
    Inode findGet(const std::string& path) const;
    bool createFile(const std::string& name);
    bool createFolder(const std::string& name);
    bool createFileWithInode(const std::string& name, uint32_t inodeId);
    bool createFolderWithInode(const std::string& name, uint32_t inodeId);
    bool remove(const std::string& name);
    std::vector<std::string> getList() const;
    void addEntry(const std::string& name, int inodeNumber);

    bool changeDirectory(const std::string& path);
    std::string currentPath() const;
    uint32_t currentDirInode() const;

    bool createFileAtPath(const std::string& path);
    bool createFolderAtPath(const std::string& path);
    bool removeByPath(const std::string& path);
    std::vector<std::string> listAtPath(const std::string& path) const;
    bool isDirectoryPath(const std::string& path) const;

    bool writeFile(const std::string& path, const std::vector<uint8_t>& data);
    bool readFile(const std::string& path, std::vector<uint8_t>& data) const;

    const std::unordered_map<uint32_t, Inode>& getInodes() const;
    const std::unordered_map<uint32_t, std::vector<DirectoryEntry>>& getDirectories() const;
    const std::unordered_map<uint32_t, std::vector<uint8_t>>& getFileData() const;
    const std::unordered_map<uint32_t, uint32_t>& getParents() const;
    void restoreState(
        const std::unordered_map<uint32_t, Inode>& inodesMap,
        const std::unordered_map<uint32_t, std::vector<DirectoryEntry>>& directoriesMap,
        const std::unordered_map<uint32_t, std::vector<uint8_t>>& fileDataMap,
        const std::unordered_map<uint32_t, uint32_t>& parentsMap,
        uint32_t currentDirInode
    );
};
