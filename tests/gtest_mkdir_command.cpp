#include "fsemulator/MkdirCommand.h"
#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <gtest/gtest.h>

class MkdirCommandTest : public ::testing::Test {
protected:
    std::string disk;

    void SetUp() override { disk = fs_test::unique_path_in_temp("mkd_cmd"); }
    void TearDown() override { fs_test::cleanup_disk_family(disk); }
};

TEST_F(MkdirCommandTest, Execute_EmptyArgs_NoNewDirectory) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    MkdirCommand cmd;
    cmd.execute(vfs, {});
    EXPECT_TRUE(vfs.list("/").empty());
}

TEST_F(MkdirCommandTest, Execute_OneArg_CreatesDirectory) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    MkdirCommand cmd;
    cmd.execute(vfs, {"alpha"});
    auto L = vfs.list("/");
    bool found = false;
    for (const auto& n : L)
        if (n == "alpha/" || n == "alpha") found = true;
    EXPECT_TRUE(found);
}

TEST_F(MkdirCommandTest, Execute_UsesFirstArgOnly) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    MkdirCommand cmd;
    cmd.execute(vfs, {"first", "second"});
    auto L = vfs.list("/");
    bool hasFirst = false, hasSecond = false;
    for (const auto& n : L) {
        if (n.find("first") != std::string::npos) hasFirst = true;
        if (n.find("second") != std::string::npos) hasSecond = true;
    }
    EXPECT_TRUE(hasFirst);
    EXPECT_FALSE(hasSecond);
}

TEST_F(MkdirCommandTest, Execute_AbsolutePath_UnderRoot) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    MkdirCommand cmd;
    cmd.execute(vfs, {"/absdir"});
    EXPECT_TRUE(vfs.getRootDirectory().isDirectoryPath("/absdir"));
}

TEST_F(MkdirCommandTest, Execute_DuplicateName_NoCrashAndStillOneEntry) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    MkdirCommand cmd;
    cmd.execute(vfs, {"twice"});
    cmd.execute(vfs, {"twice"});
    EXPECT_EQ(vfs.list("/").size(), 1u);
}

TEST_F(MkdirCommandTest, Execute_AfterNavigate_CreatesUnderCwd) {
    VirtualSystem vfs;
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    ASSERT_TRUE(vfs.createDirectory("parent"));
    ASSERT_TRUE(vfs.navigate("parent"));
    MkdirCommand cmd;
    cmd.execute(vfs, {"child"});
    ASSERT_TRUE(vfs.navigate("/parent/child"));
}

TEST_F(MkdirCommandTest, Execute_WhenNotMounted_NoEffect) {
    VirtualSystem vfs;
    MkdirCommand cmd;
    cmd.execute(vfs, {"ghost"});
    EXPECT_TRUE(vfs.list("/").empty());
}
