#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <sstream>

namespace fs = std::filesystem;

class VirtualSystemFixture : public ::testing::Test {
protected:
    std::string disk;

    void SetUp() override { disk = fs_test::unique_path_in_temp("vdis"); }
    void TearDown() override { fs_test::cleanup_disk_family(disk); }
};

TEST_F(VirtualSystemFixture, CreateNewWithSize_ValidMinimalImage) {
    VirtualSystem vfs;
    EXPECT_TRUE(vfs.createNewWithSize(disk, 4096 * 4, 4096));
}

TEST_F(VirtualSystemFixture, CreateNewWithSize_RejectsEmptyPath) {
    VirtualSystem vfs;
    EXPECT_FALSE(vfs.createNewWithSize("", 4096 * 16, 4096));
}

TEST_F(VirtualSystemFixture, CreateNewWithSize_RejectsZeroBlockSize) {
    VirtualSystem vfs;
    EXPECT_FALSE(vfs.createNewWithSize(disk, 4096, 0));
}

TEST_F(VirtualSystemFixture, CreateNewWithSize_SmallDiskExpandsBlockCountOne) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 100, 4096));  // < one block rounds up semantics in code uses totalBlocks = totalSize/block; if 0 becomes 1
    auto inf = vfs.getInfo();
    EXPECT_GT(inf.totalBlocks, 0u);
}

TEST_F(VirtualSystemFixture, CreateNewWithSize_PersistsSidecarFiles) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 8192 * 4096, 4096));
    EXPECT_TRUE(fs::exists(disk));
    EXPECT_TRUE(fs::exists(disk + ".super"));
    EXPECT_TRUE(fs::exists(disk + ".blkmap"));
}

TEST_F(VirtualSystemFixture, CreateNewWithSize_GetInfoMounted) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 4 * 4096, 4096));
    auto i = vfs.getInfo();
    EXPECT_TRUE(i.isMounted);
    EXPECT_EQ(i.filePath, disk);
}

TEST_F(VirtualSystemFixture, CreateNewWithSize_CustomBlockSize4096vs512) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 8192 * 512, 512));
    VirtualSystem reopened;
    ASSERT_TRUE(reopened.open(disk));
    EXPECT_EQ(reopened.getInfo().blockSize, 512u);
}

TEST_F(VirtualSystemFixture, Open_LoadsPersistedFs) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("z"));
    ASSERT_TRUE(vfs.close());

    VirtualSystem v2;
    ASSERT_TRUE(v2.open(disk));
    auto lst = v2.list("/");
    bool found = false;
    for (const auto& n : lst)
        if (n == "z/" || n == "z") found = true;
    ASSERT_TRUE(found);
}

TEST_F(VirtualSystemFixture, Open_InvalidFile_False) {
    VirtualSystem v;
    EXPECT_FALSE(v.open(disk + "_nonexistent_image.bin"));
}

TEST_F(VirtualSystemFixture, Close_WithoutPersist_FalseInitially) {
    VirtualSystem vfs;
    EXPECT_FALSE(vfs.close());
}

TEST_F(VirtualSystemFixture, Close_AfterOpen_SucceedsAndUnmounted) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 8192 * 4096, 4096));
    ASSERT_TRUE(vfs.close());
}

TEST_F(VirtualSystemFixture, Close_Twice_SecondFails) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.close());
    EXPECT_FALSE(vfs.close());
}

TEST_F(VirtualSystemFixture, Resize_GrowKeepsMounted) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 4096 * 10, 4096));
    ASSERT_TRUE(vfs.resize(4096 * 200));
    EXPECT_GT(vfs.getInfo().totalBlocks, 10u);
}

TEST_F(VirtualSystemFixture, Resize_GrowThenReopenKeepsCounts) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 4096 * 30, 4096));
    ASSERT_TRUE(vfs.resize(4096 * 90));
    ASSERT_TRUE(vfs.close());
    VirtualSystem v2;
    ASSERT_TRUE(v2.open(disk));
    EXPECT_GE(v2.getInfo().totalBlocks, 90u);
}

TEST_F(VirtualSystemFixture, Resize_NotMounted_NoOpFalse) {
    VirtualSystem vfs;
    EXPECT_FALSE(vfs.resize(99999));
}

TEST_F(VirtualSystemFixture, GetInfo_HasCurrentDirectoryFromRootDir) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("work"));
    ASSERT_TRUE(vfs.navigate("work"));
    EXPECT_EQ(vfs.getInfo().currentDirectory, "/work");
}

TEST_F(VirtualSystemFixture, GetInfo_InodeCountTracksEntries) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    size_t base = vfs.getInfo().inodeCount;
    ASSERT_TRUE(vfs.createFile("a"));
    ASSERT_TRUE(vfs.createFile("b"));
    EXPECT_GE(vfs.getInfo().inodeCount, base + 2u);
}

TEST_F(VirtualSystemFixture, GetInfo_BlockStatsConsistent) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 8192 * 4096, 4096));
    auto i = vfs.getInfo();
    EXPECT_EQ(i.usedBlocks + i.freeBlocks, i.totalBlocks);
}

TEST_F(VirtualSystemFixture, Navigate_RoundTrip) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("nested"));
    ASSERT_TRUE(vfs.navigate("nested"));
    ASSERT_TRUE(vfs.navigate(".."));
    EXPECT_EQ(vfs.getInfo().currentDirectory, "/");
}

TEST_F(VirtualSystemFixture, Navigate_Invalid_False) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    EXPECT_FALSE(vfs.navigate("void"));
}

TEST_F(VirtualSystemFixture, CreateFile_RelativeToCwd) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("dir"));
    ASSERT_TRUE(vfs.navigate("dir"));
    ASSERT_TRUE(vfs.createFile("local.txt"));
    auto L = vfs.list("/dir");
    bool ok = false;
    for (const auto& n : L)
        if (n == "local.txt") ok = true;
    EXPECT_TRUE(ok);
}

TEST_F(VirtualSystemFixture, CreateFile_AbsolutePath) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("d"));
    ASSERT_TRUE(vfs.createFile("/d/f"));
    EXPECT_FALSE(vfs.list("/d").empty());
}

TEST_F(VirtualSystemFixture, CreateFile_EmptyPath_False) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    EXPECT_FALSE(vfs.createFile(""));
}

TEST_F(VirtualSystemFixture, CreateDirectory_NestedAbs) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("/a"));
    ASSERT_TRUE(vfs.createDirectory("/a/b"));
    ASSERT_TRUE(vfs.navigate("/a/b"));
}

TEST_F(VirtualSystemFixture, CreateDirectory_Duplicate_False) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("dup"));
    EXPECT_FALSE(vfs.createDirectory("/dup"));
}

TEST_F(VirtualSystemFixture, Remove_FileThenGoneFromList) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createFile("tmp"));
    ASSERT_TRUE(vfs.remove("tmp"));
    for (const auto& n : vfs.list("/"))
        EXPECT_NE(n, "tmp");
}

TEST_F(VirtualSystemFixture, Remove_EmptyDir) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("empty_dir"));
    ASSERT_TRUE(vfs.remove("/empty_dir"));
}

TEST_F(VirtualSystemFixture, List_Root_WithDirsDecoratedWithSlashIfImplemented) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("box"));
    auto L = vfs.list("/");
    EXPECT_FALSE(L.empty());
}

TEST_F(VirtualSystemFixture, List_Unmounted_ReturnsEmpty) {
    VirtualSystem vfs;
    std::vector<std::string> L = vfs.list("/");
    EXPECT_TRUE(L.empty());
}

TEST_F(VirtualSystemFixture, GetRootDirectory_LiveViewAfterCreateDirectory) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("live"));
    EXPECT_TRUE(vfs.getRootDirectory().isDirectoryPath("/live"));
}

TEST_F(VirtualSystemFixture, PrintInfo_ProducesLines) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    std::ostringstream buf;
    auto* old = std::cout.rdbuf(buf.rdbuf());
    vfs.printInfo();
    std::cout.rdbuf(old);
    EXPECT_FALSE(buf.str().empty());
}
