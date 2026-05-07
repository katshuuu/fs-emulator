#include "fsemulator/RootDirectory.h"

#include <gtest/gtest.h>

#include <unordered_map>

TEST(RootDirectoryTest, Reset_StartsAtRootSlash) {
    RootDirectory root;
    root.createFolder("a");
    root.reset();
    EXPECT_EQ(root.currentPath(), "/");
}

TEST(RootDirectoryTest, Reset_ClearsUserEntries) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolder("docs"));
    root.reset();
    EXPECT_TRUE(root.getList().empty());
}

TEST(RootDirectoryTest, Reset_PreservesRootInodeStructure) {
    RootDirectory root;
    root.reset();
    EXPECT_FALSE(root.getInodes().empty());
    EXPECT_TRUE(root.getDirectories().count(0) > 0);
}

TEST(RootDirectoryTest, Reset_CurrentDirIsZero) {
    RootDirectory root;
    root.createFolder("d");
    root.changeDirectory("d");
    root.reset();
    EXPECT_EQ(root.currentDirInode(), 0u);
}

TEST(RootDirectoryTest, Reset_CallTwiceStable) {
    RootDirectory root;
    root.reset();
    root.reset();
    EXPECT_EQ(root.currentPath(), "/");
}

TEST(RootDirectoryTest, FindGet_RootPath_ReturnsDirectoryInode) {
    RootDirectory root;
    Inode in = root.findGet("/");
    EXPECT_GE(in.inodeNumber, 0);
    EXPECT_EQ(in.fileType, "directory");
}

TEST(RootDirectoryTest, FindGet_ExistingFile) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("f.txt", 1));
    Inode in = root.findGet("f.txt");
    EXPECT_EQ(in.inodeNumber, 1);
    EXPECT_EQ(in.fileType, "file");
}

TEST(RootDirectoryTest, FindGet_Missing_ReturnsNegativeInode) {
    RootDirectory root;
    Inode in = root.findGet("ghost");
    EXPECT_LT(in.inodeNumber, 0);
}

TEST(RootDirectoryTest, FindGet_AbsoluteNested) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("a", 1));
    ASSERT_TRUE(root.changeDirectory("a"));
    ASSERT_TRUE(root.createFileWithInode("b.txt", 2));
    ASSERT_TRUE(root.changeDirectory("/"));
    Inode in = root.findGet("/a/b.txt");
    EXPECT_EQ(in.inodeNumber, 2);
}

TEST(RootDirectoryTest, FindGet_RelativeFromCurrentDir) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("q", 1));
    ASSERT_TRUE(root.changeDirectory("q"));
    ASSERT_TRUE(root.createFileWithInode("r", 2));
    Inode in = root.findGet("r");
    EXPECT_EQ(in.inodeNumber, 2);
}

TEST(RootDirectoryTest, FindGet_DotNotation) {
    RootDirectory root;
    Inode in = root.findGet(".");
    EXPECT_GE(in.inodeNumber, 0);
}

TEST(RootDirectoryTest, FindGet_ParentOfRootStaysBounded) {
    RootDirectory root;
    Inode in = root.findGet("/../.");
    EXPECT_GE(in.inodeNumber, 0);
}

TEST(RootDirectoryTest, CreateFileWithInode_Normal_Succeeds) {
    RootDirectory root;
    EXPECT_TRUE(root.createFileWithInode("x", 10));
}

TEST(RootDirectoryTest, CreateFileWithInode_DuplicateName_Fails) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("x", 1));
    EXPECT_FALSE(root.createFileWithInode("x", 2));
}

TEST(RootDirectoryTest, CreateFileWithInode_DuplicateInode_Fails) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("a", 1));
    EXPECT_FALSE(root.createFileWithInode("b", 1));
}

TEST(RootDirectoryTest, CreateFileWithInode_EmptyName_Fails) {
    RootDirectory root;
    EXPECT_FALSE(root.createFileWithInode("", 1));
}

TEST(RootDirectoryTest, CreateFolderWithInode_Normal) {
    RootDirectory root;
    EXPECT_TRUE(root.createFolderWithInode("d", 5));
}

TEST(RootDirectoryTest, CreateFolderWithInode_TracksParent) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("sub", 1));
    ASSERT_TRUE(root.changeDirectory("sub"));
    EXPECT_EQ(root.currentPath(), "/sub");
}

TEST(RootDirectoryTest, CreateFolderWithInode_BlockDuplicateInode) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("a", 1));
    EXPECT_FALSE(root.createFolderWithInode("b", 1));
}

TEST(RootDirectoryTest, CreateFolderWithInode_EmptyName_Fails) {
    RootDirectory root;
    EXPECT_FALSE(root.createFolderWithInode("", 2));
}

TEST(RootDirectoryTest, CreateFile_AutoInode) {
    RootDirectory root;
    ASSERT_TRUE(root.createFile("auto"));
    auto list = root.getList();
    ASSERT_EQ(list.size(), 1u);
}

TEST(RootDirectoryTest, CreateFolder_AutoInode) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolder("dir"));
    EXPECT_TRUE(root.isDirectoryPath("dir"));
}

TEST(RootDirectoryTest, Remove_ExistingFile) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("t", 1));
    EXPECT_TRUE(root.remove("t"));
    EXPECT_LT(root.findGet("t").inodeNumber, 0);
}

TEST(RootDirectoryTest, Remove_NonEmptyDir_Fails) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("p", 1));
    ASSERT_TRUE(root.changeDirectory("p"));
    ASSERT_TRUE(root.createFileWithInode("inner", 2));
    ASSERT_TRUE(root.changeDirectory("/"));
    EXPECT_FALSE(root.remove("p"));
}

TEST(RootDirectoryTest, Remove_EmptyDir) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("p", 1));
    EXPECT_TRUE(root.remove("p"));
}

TEST(RootDirectoryTest, Remove_Missing_False) {
    RootDirectory root;
    EXPECT_FALSE(root.remove("none"));
}

TEST(RootDirectoryTest, Remove_DotDotEntryNotPresent) {
    RootDirectory root;
    EXPECT_FALSE(root.remove(".."));
}

TEST(RootDirectoryTest, GetList_MarksDirsWithSlash) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("d", 1));
    ASSERT_TRUE(root.createFileWithInode("f", 2));
    auto list = root.getList();
    bool hasDir = false, hasFile = false;
    for (const auto& n : list) {
        if (n == "d/") hasDir = true;
        if (n == "f") hasFile = true;
    }
    EXPECT_TRUE(hasDir);
    EXPECT_TRUE(hasFile);
}

TEST(RootDirectoryTest, GetList_EmptyDir) {
    RootDirectory root;
    EXPECT_TRUE(root.getList().empty());
}

TEST(RootDirectoryTest, GetList_SortedByImplementation) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("b", 1));
    ASSERT_TRUE(root.createFileWithInode("a", 2));
    auto list = root.getList();
    EXPECT_EQ(list.size(), 2u);
}

TEST(RootDirectoryTest, AddEntry_AppendsToCurrent) {
    RootDirectory root;
    root.addEntry("legacy", 99);
    bool found = false;
    for (const auto& n : root.getList())
        if (n == "legacy") found = true;
    EXPECT_TRUE(found);
}

TEST(RootDirectoryTest, AddEntry_IgnoresEmptyName) {
    RootDirectory root;
    size_t before = root.getList().size();
    root.addEntry("", 1);
    EXPECT_EQ(root.getList().size(), before);
}

TEST(RootDirectoryTest, ChangeDirectory_IntoChild) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("c", 1));
    EXPECT_TRUE(root.changeDirectory("c"));
}

TEST(RootDirectoryTest, ChangeDirectory_Parent) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("c", 1));
    ASSERT_TRUE(root.changeDirectory("c"));
    ASSERT_TRUE(root.changeDirectory(".."));
    EXPECT_EQ(root.currentPath(), "/");
}

TEST(RootDirectoryTest, ChangeDirectory_AbsolutePath) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("z", 1));
    ASSERT_TRUE(root.changeDirectory("/z"));
}

TEST(RootDirectoryTest, ChangeDirectory_Invalid_False) {
    RootDirectory root;
    EXPECT_FALSE(root.changeDirectory("nope"));
}

TEST(RootDirectoryTest, ChangeDirectory_FileNotDir_False) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("f", 1));
    EXPECT_FALSE(root.changeDirectory("f"));
}

TEST(RootDirectoryTest, ChangeDirectory_Dot_NoOpSuccess) {
    RootDirectory root;
    EXPECT_TRUE(root.changeDirectory("."));
}

TEST(RootDirectoryTest, CurrentDirInode_Root_IsZero) {
    RootDirectory root;
    EXPECT_EQ(root.currentDirInode(), 0u);
}

TEST(RootDirectoryTest, CurrentPath_BuildsSlashSeparated) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("a", 1));
    ASSERT_TRUE(root.changeDirectory("a"));
    ASSERT_TRUE(root.createFolderWithInode("b", 2));
    ASSERT_TRUE(root.changeDirectory("b"));
    EXPECT_EQ(root.currentPath(), "/a/b");
}

TEST(RootDirectoryTest, CreateFileAtPath_InNestedFolder) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("proj", 1));
    ASSERT_TRUE(root.createFileAtPath("/proj/readme.txt"));
    ASSERT_TRUE(root.changeDirectory("/proj"));
    bool ok = false;
    for (const auto& n : root.getList())
        if (n == "readme.txt") ok = true;
    EXPECT_TRUE(ok);
}

TEST(RootDirectoryTest, CreateFileAtPath_RelativeComponents) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("d", 1));
    ASSERT_TRUE(root.createFileAtPath("d/x"));
    ASSERT_TRUE(root.changeDirectory("d"));
    EXPECT_FALSE(root.getList().empty());
}

TEST(RootDirectoryTest, CreateFileAtPath_InvalidParent_False) {
    RootDirectory root;
    EXPECT_FALSE(root.createFileAtPath("/missing/file"));
}

TEST(RootDirectoryTest, CreateFolderAtPath_DeepAbsolute) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderAtPath("/level1"));
    ASSERT_TRUE(root.changeDirectory("/level1"));
}

TEST(RootDirectoryTest, CreateFolderAtPath_Duplicate_False) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderAtPath("/only"));
    EXPECT_FALSE(root.createFolderAtPath("/only"));
}

TEST(RootDirectoryTest, RemoveByPath_AbsoluteFile) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileAtPath("/toremove"));
    EXPECT_TRUE(root.removeByPath("/toremove"));
}

TEST(RootDirectoryTest, RemoveByPath_Nested) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("d", 1));
    ASSERT_TRUE(root.createFileAtPath("/d/f"));
    EXPECT_TRUE(root.removeByPath("/d/f"));
}

TEST(RootDirectoryTest, RemoveByPath_BadPath_False) {
    RootDirectory root;
    EXPECT_FALSE(root.removeByPath("/none"));
}

TEST(RootDirectoryTest, ListAtPath_RootShowsEntries) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("a", 1));
    ASSERT_TRUE(root.createFolderWithInode("d", 2));
    auto L = root.listAtPath("/");
    ASSERT_GE(L.size(), 2u);
}

TEST(RootDirectoryTest, ListAtPath_EmptyNested) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("e", 1));
    EXPECT_TRUE(root.listAtPath("/e").empty());
}

TEST(RootDirectoryTest, ListAtPath_InvalidReturnsEmpty) {
    RootDirectory root;
    EXPECT_TRUE(root.listAtPath("/bad").empty());
}

TEST(RootDirectoryTest, IsDirectoryPath_RootTrue) {
    RootDirectory root;
    EXPECT_TRUE(root.isDirectoryPath("/"));
}

TEST(RootDirectoryTest, IsDirectoryPath_FileFalse) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("f", 1));
    EXPECT_FALSE(root.isDirectoryPath("/f"));
}

TEST(RootDirectoryTest, IsDirectoryPath_FolderTrue) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("d", 1));
    EXPECT_TRUE(root.isDirectoryPath("/d"));
}

TEST(RootDirectoryTest, WriteThenRead_FileRoundTrip) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("dat", 1));
    std::vector<uint8_t> payload{1, 2, 3, 4, 5};
    ASSERT_TRUE(root.writeFile("/dat", payload));
    std::vector<uint8_t> back;
    ASSERT_TRUE(root.readFile("/dat", back));
    EXPECT_EQ(back, payload);
}

TEST(RootDirectoryTest, WriteFile_Directory_False) {
    RootDirectory root;
    ASSERT_TRUE(root.createFolderWithInode("d", 1));
    std::vector<uint8_t> p{9};
    EXPECT_FALSE(root.writeFile("/d", p));
}

TEST(RootDirectoryTest, ReadFile_Missing_ReturnsFalse) {
    RootDirectory root;
    std::vector<uint8_t> buf;
    EXPECT_FALSE(root.readFile("/gone", buf));
}

TEST(RootDirectoryTest, WriteFile_OverwriteSize) {
    RootDirectory root;
    ASSERT_TRUE(root.createFileWithInode("g", 1));
    ASSERT_TRUE(root.writeFile("/g", {1}));
    ASSERT_TRUE(root.writeFile("/g", {1, 2, 3, 4}));
    std::vector<uint8_t> b;
    ASSERT_TRUE(root.readFile("/g", b));
    ASSERT_EQ(b.size(), 4u);
}

TEST(RootDirectoryTest, RestoreState_ReplaysMaps) {
    RootDirectory root;
    std::unordered_map<uint32_t, Inode> inodes;
    Inode rr;
    rr.inodeNumber = 0;
    rr.fileType = "directory";
    rr.systemId = "virtual-system";
    inodes[0] = rr;

    std::unordered_map<uint32_t, std::vector<DirectoryEntry>> dirs;
    dirs[0] = {};

    root.restoreState(inodes, dirs, {}, {{0u, 0u}}, 0);
    EXPECT_EQ(root.currentDirInode(), 0u);
}

TEST(RootDirectoryTest, RestoreState_EmptyTriggersResetFallback) {
    RootDirectory root;
    root.restoreState({}, {}, {}, {}, 0);
    EXPECT_EQ(root.currentPath(), "/");
}

TEST(RootDirectoryTest, RestoreState_FixesMissingRootInode) {
    RootDirectory root;
    std::unordered_map<uint32_t, Inode> inodes;
    std::unordered_map<uint32_t, std::vector<DirectoryEntry>> dirs;
    dirs[0] = {};
    root.restoreState(inodes, dirs, {}, {}, 0);
    EXPECT_TRUE(root.findGet("/").inodeNumber >= 0);
}
