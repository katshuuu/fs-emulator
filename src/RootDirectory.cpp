#include "fsemulator/RootDirectory.h"

#include <algorithm>
#include <limits>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace {
constexpr uint32_t kInvalidInode = std::numeric_limits<uint32_t>::max();
std::string nowStamp() {
    time_t t = time(nullptr);
    tm local{};
#if defined(_WIN32)
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    std::ostringstream out;
    out << (local.tm_year + 1900) << "-"
        << std::setfill('0') << std::setw(2) << (local.tm_mon + 1) << "-"
        << std::setfill('0') << std::setw(2) << local.tm_mday << " "
        << std::setfill('0') << std::setw(2) << local.tm_hour << ":"
        << std::setfill('0') << std::setw(2) << local.tm_min << ":"
        << std::setfill('0') << std::setw(2) << local.tm_sec;
    return out.str();
}
}

RootDirectory::RootDirectory() {
    reset();
}

void RootDirectory::reset() {
    inodes.clear();
    directories.clear();
    fileData.clear();
    parentDir.clear();

    Inode root;
    root.inodeNumber = static_cast<int>(rootInodeId);
    root.fileType = "directory";
    root.sizeBytes = 0;
    root.systemId = systemId;
    root.createdAt = nowStamp();
    root.modifiedAt = root.createdAt;
    inodes.emplace(rootInodeId, root);
    directories.emplace(rootInodeId, std::vector<DirectoryEntry>{});
    parentDir[rootInodeId] = rootInodeId;
    currentDir = rootInodeId;
}

Inode RootDirectory::findGet(const std::string& path) const {
    uint32_t inodeId = resolvePathToInode(path, true);
    if (inodeId == kInvalidInode) {
        Inode invalid;
        invalid.inodeNumber = -1;
        invalid.fileType = "file";
        return invalid;
    }

    auto it = inodes.find(inodeId);
    if (it == inodes.end()) {
        Inode invalid;
        invalid.inodeNumber = -1;
        invalid.fileType = "file";
        return invalid;
    }
    return it->second;
}

bool RootDirectory::createFile(const std::string& name) {
    uint32_t newInode = 0;
    for (const auto& [inodeId, _] : inodes) {
        if (inodeId >= newInode) newInode = inodeId + 1;
    }
    return createFileWithInode(name, newInode);
}

bool RootDirectory::createFolder(const std::string& name) {
    uint32_t newInode = 0;
    for (const auto& [inodeId, _] : inodes) {
        if (inodeId >= newInode) newInode = inodeId + 1;
    }
    return createFolderWithInode(name, newInode);
}

bool RootDirectory::createFileWithInode(const std::string& name, uint32_t inodeId) {
    if (name.empty() || nameExists(currentDir, name) || inodes.count(inodeId)) return false;
    Inode node;
    node.inodeNumber = static_cast<int>(inodeId);
    node.fileType = "file";
    node.sizeBytes = 0;
    node.systemId = systemId;
    node.createdAt = nowStamp();
    node.modifiedAt = node.createdAt;
    inodes.emplace(inodeId, node);
    fileData[inodeId] = {};
    directories[currentDir].emplace_back(name, inodeId, systemId, std::to_string(currentDir));
    return true;
}

bool RootDirectory::createFolderWithInode(const std::string& name, uint32_t inodeId) {
    if (name.empty() || nameExists(currentDir, name) || inodes.count(inodeId)) return false;
    Inode node;
    node.inodeNumber = static_cast<int>(inodeId);
    node.fileType = "directory";
    node.sizeBytes = 0;
    node.systemId = systemId;
    node.createdAt = nowStamp();
    node.modifiedAt = node.createdAt;
    inodes.emplace(inodeId, node);
    directories[inodeId] = {};
    parentDir[inodeId] = currentDir;
    directories[currentDir].emplace_back(name, inodeId, systemId, std::to_string(currentDir));
    return true;
}

bool RootDirectory::remove(const std::string& name) {
    auto& entries = directories[currentDir];
    auto it = std::find_if(entries.begin(), entries.end(), [&](const DirectoryEntry& e) {
        return e.name == name;
    });
    if (it == entries.end()) return false;

    uint32_t inodeId = static_cast<uint32_t>(it->inodeNumber);
    auto inodeIt = inodes.find(inodeId);
    if (inodeIt == inodes.end()) return false;

    if (inodeIt->second.fileType == "directory") {
        if (inodeId == rootInodeId) return false;
        auto dirIt = directories.find(inodeId);
        if (dirIt != directories.end() && !dirIt->second.empty()) return false;
        directories.erase(inodeId);
        parentDir.erase(inodeId);
    } else {
        fileData.erase(inodeId);
    }

    inodes.erase(inodeId);
    entries.erase(it);
    return true;
}

std::vector<std::string> RootDirectory::getList() const {
    std::vector<std::string> names;
    auto it = directories.find(currentDir);
    if (it == directories.end()) return names;

    for (const auto& entry : it->second) {
        auto inodeIt = inodes.find(static_cast<uint32_t>(entry.inodeNumber));
        if (inodeIt != inodes.end() && inodeIt->second.fileType == "directory") names.push_back(entry.name + "/");
        else names.push_back(entry.name);
    }
    return names;
}

void RootDirectory::addEntry(const std::string& name, int inodeNumber) {
    if (name.empty() || inodeNumber < 0) return;
    directories[currentDir].emplace_back(name, static_cast<uint32_t>(inodeNumber));
}

bool RootDirectory::changeDirectory(const std::string& path) {
    uint32_t target = resolveDirectory(path, true);
    if (target == kInvalidInode) return false;
    currentDir = target;
    return true;
}

std::string RootDirectory::currentPath() const {
    if (currentDir == rootInodeId) return "/";

    std::vector<std::string> parts;
    uint32_t cursor = currentDir;
    while (cursor != rootInodeId) {
        auto parentIt = parentDir.find(cursor);
        if (parentIt == parentDir.end()) break;
        uint32_t p = parentIt->second;

        auto siblingsIt = directories.find(p);
        if (siblingsIt == directories.end()) break;
        auto nameIt = std::find_if(siblingsIt->second.begin(), siblingsIt->second.end(), [&](const DirectoryEntry& e) {
            return e.inodeNumber == static_cast<int>(cursor);
        });
        if (nameIt == siblingsIt->second.end()) break;
        parts.push_back(nameIt->name);
        cursor = p;
    }

    std::reverse(parts.begin(), parts.end());
    std::string out = "/";
    for (size_t i = 0; i < parts.size(); ++i) {
        out += parts[i];
        if (i + 1 < parts.size()) out += "/";
    }
    return out;
}

uint32_t RootDirectory::currentDirInode() const {
    return currentDir;
}

bool RootDirectory::createFileAtPath(const std::string& path) {
    std::string parentPath = parentPathOf(path);
    std::string name = baseNameOf(path);
    if (name.empty()) return false;

    uint32_t old = currentDir;
    uint32_t targetDir = resolveDirectory(parentPath, true);
    if (targetDir == kInvalidInode) return false;

    currentDir = targetDir;
    bool ok = createFile(name);
    currentDir = old;
    return ok;
}

bool RootDirectory::createFolderAtPath(const std::string& path) {
    std::string parentPath = parentPathOf(path);
    std::string name = baseNameOf(path);
    if (name.empty()) return false;

    uint32_t old = currentDir;
    uint32_t targetDir = resolveDirectory(parentPath, true);
    if (targetDir == kInvalidInode) return false;

    currentDir = targetDir;
    bool ok = createFolder(name);
    currentDir = old;
    return ok;
}

bool RootDirectory::removeByPath(const std::string& path) {
    std::string parentPath = parentPathOf(path);
    std::string name = baseNameOf(path);
    if (name.empty()) return false;

    uint32_t old = currentDir;
    uint32_t targetDir = resolveDirectory(parentPath, true);
    if (targetDir == kInvalidInode) return false;

    currentDir = targetDir;
    bool ok = remove(name);
    currentDir = old;
    return ok;
}

std::vector<std::string> RootDirectory::listAtPath(const std::string& path) const {
    uint32_t targetDir = resolveDirectory(path.empty() ? "." : path, true);
    if (targetDir == kInvalidInode) return {};

    std::vector<std::string> names;
    auto it = directories.find(targetDir);
    if (it == directories.end()) return names;
    for (const auto& entry : it->second) {
        auto inodeIt = inodes.find(static_cast<uint32_t>(entry.inodeNumber));
        if (inodeIt != inodes.end() && inodeIt->second.fileType == "directory") names.push_back(entry.name + "/");
        else names.push_back(entry.name);
    }
    return names;
}

bool RootDirectory::isDirectoryPath(const std::string& path) const {
    uint32_t inodeId = resolvePathToInode(path, true);
    if (inodeId == kInvalidInode) return false;
    auto it = inodes.find(inodeId);
    return it != inodes.end() && it->second.fileType == "directory";
}

bool RootDirectory::writeFile(const std::string& path, const std::vector<uint8_t>& data) {
    uint32_t inodeId = resolvePathToInode(path, true);
    if (inodeId == kInvalidInode) return false;

    auto inodeIt = inodes.find(inodeId);
    if (inodeIt == inodes.end() || inodeIt->second.fileType == "directory") return false;

    fileData[inodeId] = data;
    inodeIt->second.sizeBytes = data.size();
    inodeIt->second.modifiedAt = nowStamp();
    return true;
}

bool RootDirectory::readFile(const std::string& path, std::vector<uint8_t>& data) const {
    uint32_t inodeId = resolvePathToInode(path, true);
    if (inodeId == kInvalidInode) return false;

    auto inodeIt = inodes.find(inodeId);
    if (inodeIt == inodes.end() || inodeIt->second.fileType == "directory") return false;

    auto dataIt = fileData.find(inodeId);
    if (dataIt == fileData.end()) return false;
    data = dataIt->second;
    return true;
}

const std::unordered_map<uint32_t, Inode>& RootDirectory::getInodes() const {
    return inodes;
}

const std::unordered_map<uint32_t, std::vector<DirectoryEntry>>& RootDirectory::getDirectories() const {
    return directories;
}

const std::unordered_map<uint32_t, std::vector<uint8_t>>& RootDirectory::getFileData() const {
    return fileData;
}

const std::unordered_map<uint32_t, uint32_t>& RootDirectory::getParents() const {
    return parentDir;
}

void RootDirectory::restoreState(
    const std::unordered_map<uint32_t, Inode>& inodesMap,
    const std::unordered_map<uint32_t, std::vector<DirectoryEntry>>& directoriesMap,
    const std::unordered_map<uint32_t, std::vector<uint8_t>>& fileDataMap,
    const std::unordered_map<uint32_t, uint32_t>& parentsMap,
    uint32_t currentDirInode
) {
    inodes = inodesMap;
    directories = directoriesMap;
    fileData = fileDataMap;
    parentDir = parentsMap;
    currentDir = currentDirInode;

    if (inodes.empty()) reset();
    if (!inodes.count(rootInodeId)) {
        Inode root;
        root.inodeNumber = static_cast<int>(rootInodeId);
        root.fileType = "directory";
        root.systemId = systemId;
        inodes.emplace(rootInodeId, root);
    }
    if (!directories.count(rootInodeId)) directories[rootInodeId] = {};
    if (!parentDir.count(rootInodeId)) parentDir[rootInodeId] = rootInodeId;
    if (!inodes.count(currentDir)) currentDir = rootInodeId;
}

uint32_t RootDirectory::resolvePathToInode(const std::string& path, bool fromCurrent) const {
    std::string normalized = normalize(path.empty() ? "." : path);
    uint32_t cursor = (normalized.size() > 0 && normalized[0] == '/') ? rootInodeId : (fromCurrent ? currentDir : rootInodeId);

    for (const auto& part : split(normalized)) {
        if (part == ".") continue;
        if (part == "..") {
            auto p = parentDir.find(cursor);
            if (p == parentDir.end()) return kInvalidInode;
            cursor = p->second;
            continue;
        }

        auto dirIt = directories.find(cursor);
        if (dirIt == directories.end()) return kInvalidInode;
        auto item = std::find_if(dirIt->second.begin(), dirIt->second.end(), [&](const DirectoryEntry& e) {
            return e.name == part;
        });
        if (item == dirIt->second.end()) return kInvalidInode;
        cursor = static_cast<uint32_t>(item->inodeNumber);
    }
    return cursor;
}

uint32_t RootDirectory::resolveDirectory(const std::string& path, bool fromCurrent) const {
    uint32_t inodeId = resolvePathToInode(path.empty() ? "." : path, fromCurrent);
    if (inodeId == kInvalidInode) return kInvalidInode;
    auto inodeIt = inodes.find(inodeId);
    if (inodeIt == inodes.end() || inodeIt->second.fileType != "directory") return kInvalidInode;
    return inodeId;
}

std::string RootDirectory::normalize(const std::string& path) const {
    std::string out = path;
    std::replace(out.begin(), out.end(), '\\', '/');
    if (out.empty()) out = ".";
    return out;
}

std::vector<std::string> RootDirectory::split(const std::string& path) const {
    std::vector<std::string> result;
    std::istringstream iss(path);
    std::string token;
    while (std::getline(iss, token, '/')) {
        if (!token.empty()) result.push_back(token);
    }
    return result;
}

std::string RootDirectory::parentPathOf(const std::string& path) const {
    std::string normalized = normalize(path);
    size_t slash = normalized.find_last_of('/');
    if (slash == std::string::npos) return ".";
    if (slash == 0) return "/";
    return normalized.substr(0, slash);
}

std::string RootDirectory::baseNameOf(const std::string& path) const {
    std::string normalized = normalize(path);
    size_t slash = normalized.find_last_of('/');
    if (slash == std::string::npos) return normalized;
    if (slash + 1 >= normalized.size()) return {};
    return normalized.substr(slash + 1);
}

bool RootDirectory::nameExists(uint32_t dirId, const std::string& name) const {
    auto it = directories.find(dirId);
    if (it == directories.end()) return false;
    return std::any_of(it->second.begin(), it->second.end(), [&](const DirectoryEntry& e) {
        return e.name == name;
    });
}
