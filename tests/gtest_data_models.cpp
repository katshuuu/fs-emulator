#include "fsemulator/DirectoryEntry.h"
#include "fsemulator/Inode.h"
#include "fsemulator/SystemInfo.h"

#include <gtest/gtest.h>

#include <string>

TEST(DirectoryEntryTest, Constructor_SetsNameField) {
    DirectoryEntry e("notes.txt", 10);
    EXPECT_EQ(e.name, "notes.txt");
}

TEST(DirectoryEntryTest, Constructor_SetsInodeNumber) {
    DirectoryEntry e("alpha", 42);
    EXPECT_EQ(e.inodeNumber, 42);
}

TEST(DirectoryEntryTest, Constructor_FormatsIdAsNameAndInode) {
    DirectoryEntry e("alpha", 42);
    EXPECT_EQ(e.id, "alpha#42");
}

TEST(DirectoryEntryTest, Constructor_UsesProvidedSystemId) {
    DirectoryEntry e("alpha", 1, "sys-A");
    EXPECT_EQ(e.systemId, "sys-A");
}

TEST(DirectoryEntryTest, Constructor_UsesProvidedParentInodeId) {
    DirectoryEntry e("alpha", 1, "sys-A", "15");
    EXPECT_EQ(e.parentInodeId, "15");
}

TEST(DirectoryEntryTest, Constructor_DefaultArgumentsMatchContract) {
    DirectoryEntry e;
    EXPECT_EQ(e.name, "");
    EXPECT_EQ(e.inodeNumber, 0);
    EXPECT_EQ(e.id, "#0");
    EXPECT_EQ(e.systemId, "virtual-system");
    EXPECT_EQ(e.parentInodeId, "0");
}

TEST(InodeTest, DefaultConstructor_SetsFileTypeFile) {
    Inode inode;
    EXPECT_EQ(inode.fileType, "file");
}

TEST(InodeTest, DefaultConstructor_InodeNumberIsZero) {
    Inode inode;
    EXPECT_EQ(inode.inodeNumber, 0);
}

TEST(InodeTest, DefaultConstructor_SizeBytesIsZero) {
    Inode inode;
    EXPECT_EQ(inode.sizeBytes, 0u);
}

TEST(InodeTest, Fields_CanBeAssignedAndReadBack) {
    Inode inode;
    inode.inodeNumber = 7;
    inode.fileType = "directory";
    inode.sizeBytes = 1024;
    inode.systemId = "sys";
    EXPECT_EQ(inode.inodeNumber, 7);
    EXPECT_EQ(inode.fileType, "directory");
    EXPECT_EQ(inode.sizeBytes, 1024u);
    EXPECT_EQ(inode.systemId, "sys");
}

TEST(InodeTest, Timestamps_CanStoreArbitraryText) {
    Inode inode;
    inode.createdAt = "2026-05-07T10:00:00Z";
    inode.modifiedAt = "2026-05-07T10:30:00Z";
    EXPECT_FALSE(inode.createdAt.empty());
    EXPECT_FALSE(inode.modifiedAt.empty());
}

TEST(SystemInfoTest, Defaults_MountedFlagFalse) {
    SystemInfo info;
    EXPECT_FALSE(info.isMounted);
}

TEST(SystemInfoTest, Defaults_NumericFieldsAreZero) {
    SystemInfo info;
    EXPECT_EQ(info.totalBlocks, 0u);
    EXPECT_EQ(info.blockSize, 0u);
    EXPECT_EQ(info.freeBlocks, 0u);
    EXPECT_EQ(info.usedBlocks, 0u);
    EXPECT_EQ(info.inodeCount, 0u);
}

TEST(SystemInfoTest, DefaultCurrentDirectoryIsRoot) {
    SystemInfo info;
    EXPECT_EQ(info.currentDirectory, "/");
}

TEST(SystemInfoTest, Fields_AcceptRuntimeValues) {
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

    EXPECT_EQ(info.id, "virtual-system");
    EXPECT_EQ(info.filePath, "/tmp/image.fs");
    EXPECT_TRUE(info.isMounted);
    EXPECT_EQ(info.currentDirectory, "/docs");
}

TEST(SystemInfoTest, DerivedInvariant_UsedPlusFreeCanEqualTotal) {
    SystemInfo info;
    info.totalBlocks = 128;
    info.freeBlocks = 80;
    info.usedBlocks = 48;
    EXPECT_EQ(info.usedBlocks + info.freeBlocks, info.totalBlocks);
}
