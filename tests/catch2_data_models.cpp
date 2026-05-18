#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "fsemulator/DirectoryEntry.h"
#include "fsemulator/Inode.h"
#include "fsemulator/SystemInfo.h"

#include <string>

TEST_CASE("DirectoryEntry constructor sets name", "[DirectoryEntry]") {
    DirectoryEntry e("notes.txt", 10);
    REQUIRE(e.name == "notes.txt");
}

TEST_CASE("DirectoryEntry constructor sets inode", "[DirectoryEntry]") {
    DirectoryEntry e("alpha", 42);
    REQUIRE(e.inodeNumber == 42);
}

TEST_CASE("DirectoryEntry formats id as name and inode", "[DirectoryEntry]") {
    DirectoryEntry e("alpha", 42);
    REQUIRE(e.id == "alpha#42");
}

TEST_CASE("DirectoryEntry uses provided system id", "[DirectoryEntry]") {
    DirectoryEntry e("alpha", 1, "sys-A");
    REQUIRE(e.systemId == "sys-A");
}

TEST_CASE("DirectoryEntry uses provided parent inode id", "[DirectoryEntry]") {
    DirectoryEntry e("alpha", 1, "sys-A", "15");
    REQUIRE(e.parentInodeId == "15");
}

TEST_CASE("DirectoryEntry default arguments match contract", "[DirectoryEntry]") {
    DirectoryEntry e;
    REQUIRE(e.name == "");
    REQUIRE(e.inodeNumber == 0);
    REQUIRE(e.id == "#0");
    REQUIRE(e.systemId == "virtual-system");
    REQUIRE(e.parentInodeId == "0");
}

TEST_CASE("Inode default constructor sets file type", "[Inode]") {
    Inode inode;
    REQUIRE(inode.fileType == "file");
}

TEST_CASE("Inode default constructor sets inode number", "[Inode]") {
    Inode inode;
    REQUIRE(inode.inodeNumber == 0);
}

TEST_CASE("Inode default constructor sets size bytes", "[Inode]") {
    Inode inode;
    REQUIRE(inode.sizeBytes == 0u);
}

TEST_CASE("Inode fields can be assigned and read back", "[Inode]") {
    Inode inode;
    inode.inodeNumber = 7;
    inode.fileType = "directory";
    inode.sizeBytes = 1024;
    inode.systemId = "sys";

    REQUIRE(inode.inodeNumber == 7);
    REQUIRE(inode.fileType == "directory");
    REQUIRE(inode.sizeBytes == 1024u);
    REQUIRE(inode.systemId == "sys");
}

TEST_CASE("Inode timestamps can store arbitrary text", "[Inode]") {
    Inode inode;
    inode.createdAt = "2026-05-07T10:00:00Z";
    inode.modifiedAt = "2026-05-07T10:30:00Z";
    REQUIRE_FALSE(inode.createdAt.empty());
    REQUIRE_FALSE(inode.modifiedAt.empty());
}

TEST_CASE("SystemInfo defaults mounted flag to false", "[SystemInfo]") {
    SystemInfo info;
    REQUIRE_FALSE(info.isMounted);
}

TEST_CASE("SystemInfo numeric defaults are zero", "[SystemInfo]") {
    SystemInfo info;
    REQUIRE(info.totalBlocks == 0u);
    REQUIRE(info.blockSize == 0u);
    REQUIRE(info.freeBlocks == 0u);
    REQUIRE(info.usedBlocks == 0u);
    REQUIRE(info.inodeCount == 0u);
}

TEST_CASE("SystemInfo default current directory is root", "[SystemInfo]") {
    SystemInfo info;
    REQUIRE(info.currentDirectory == "/");
}

TEST_CASE("SystemInfo fields accept runtime values", "[SystemInfo]") {
    SystemInfo info;
    info.id = "virtual-system";
    info.filePath = "/tmp/image.fs";
    info.isMounted = true;
    info.totalBlocks = 100;
    info.blockSize = 4096;
    info.freeBlocks = 60;
    info.usedBlocks = 40;
    info.inodeCount = 12;
    info.currentDirectory = "/docs";

    REQUIRE(info.id == "virtual-system");
    REQUIRE(info.filePath == "/tmp/image.fs");
    REQUIRE(info.isMounted);
    REQUIRE(info.currentDirectory == "/docs");
}

TEST_CASE("SystemInfo used plus free can equal total", "[SystemInfo]") {
    SystemInfo info;
    info.totalBlocks = 128;
    info.freeBlocks = 80;
    info.usedBlocks = 48;
    REQUIRE(info.usedBlocks + info.freeBlocks == info.totalBlocks);
}
