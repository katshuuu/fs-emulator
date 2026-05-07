#include "fsemulator/Superblock.h"
#include "test_helpers.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <limits>
#include <sstream>

namespace fs = std::filesystem;

class SuperblockTest : public ::testing::Test {
protected:
    std::string path;

    void SetUp() override { path = fs_test::unique_path_in_temp("superblock") + ".bin"; }
    void TearDown() override {
        std::error_code ec;
        fs::remove(path, ec);
    }
};

TEST_F(SuperblockTest, SaveOverload_WritesAllFields) {
    Superblock sb;
    sb.id = "id-a";
    sb.version = 9;
    sb.totalBlocks = 1000;
    sb.blockSizeBytes = 2048;
    sb.rootInodeIndex = 7;
    sb.systemId = "sys-1";
    sb.updateCounters(40, 12);
    ASSERT_TRUE(sb.save(path));

    Superblock in;
    ASSERT_TRUE(in.load(path));
    EXPECT_EQ(in.id, "id-a");
    EXPECT_EQ(in.version, 9u);
    EXPECT_EQ(in.totalBlocks, 1000u);
    EXPECT_EQ(in.usedBlocks, 40u);
    EXPECT_EQ(in.inodeCount, 12u);
    EXPECT_EQ(in.blockSizeBytes, 2048u);
    EXPECT_EQ(in.getRoot(), 7);
    EXPECT_EQ(in.systemId, "sys-1");
}

TEST_F(SuperblockTest, SaveOverload_RewriteUpdatesFile) {
    Superblock sb;
    sb.totalBlocks = 1;
    ASSERT_TRUE(sb.save(path));
    sb.totalBlocks = 999;
    ASSERT_TRUE(sb.save(path));

    Superblock in;
    ASSERT_TRUE(in.load(path));
    EXPECT_EQ(in.totalBlocks, 999u);
}

TEST_F(SuperblockTest, LoadOverload_InvalidFile_ReturnsFalse) {
    Superblock sb;
    EXPECT_FALSE(sb.load(path + "_missing"));
}

TEST_F(SuperblockTest, SaveWithoutSetFilePath_ReturnsFalse) {
    Superblock sb;
    EXPECT_FALSE(sb.save());
}

TEST_F(SuperblockTest, LoadWithoutSetFilePath_ReturnsFalse) {
    Superblock sb;
    EXPECT_FALSE(sb.load());
}

TEST_F(SuperblockTest, SaveWithSetFilePath_UsesMemberPath) {
    Superblock sb;
    sb.setFilePath(path);
    sb.totalBlocks = 3;
    ASSERT_TRUE(sb.save());
    Superblock in;
    in.setFilePath(path);
    ASSERT_TRUE(in.load());
    EXPECT_EQ(in.totalBlocks, 3u);
}

TEST_F(SuperblockTest, LoadWithSetFilePath_ReadsMemberPath) {
    Superblock sb;
    ASSERT_TRUE(sb.save(path));
    Superblock in;
    in.setFilePath(path);
    ASSERT_TRUE(in.load());
    EXPECT_GT(in.totalBlocks + in.blockSizeBytes, 0u);
}

TEST_F(SuperblockTest, UpdateCounters_Negative_ClampedToZero) {
    Superblock sb;
    sb.updateCounters(-5, -1);
    EXPECT_EQ(sb.usedBlocks, 0u);
    EXPECT_EQ(sb.inodeCount, 0u);
}

TEST_F(SuperblockTest, UpdateCounters_Positive_SetsValues) {
    Superblock sb;
    sb.updateCounters(10, 20);
    EXPECT_EQ(sb.usedBlocks, 10u);
    EXPECT_EQ(sb.inodeCount, 20u);
}

TEST_F(SuperblockTest, UpdateCounters_ZeroAllowed) {
    Superblock sb;
    sb.updateCounters(0, 0);
    EXPECT_EQ(sb.usedBlocks, 0u);
    EXPECT_EQ(sb.inodeCount, 0u);
}

TEST_F(SuperblockTest, UpdateCounters_LargeValues_Preserved) {
    Superblock sb;
    const int maxInt = std::numeric_limits<int>::max();
    sb.updateCounters(maxInt, maxInt);
    EXPECT_EQ(sb.usedBlocks, static_cast<size_t>(maxInt));
    EXPECT_EQ(sb.inodeCount, static_cast<size_t>(maxInt));
}

TEST_F(SuperblockTest, GetRoot_ReturnsRootInodeIndex) {
    Superblock sb;
    sb.rootInodeIndex = 42;
    EXPECT_EQ(sb.getRoot(), 42);
}

TEST_F(SuperblockTest, GetRoot_AfterLoad) {
    Superblock sb;
    sb.rootInodeIndex = 5;
    ASSERT_TRUE(sb.save(path));
    Superblock in;
    ASSERT_TRUE(in.load(path));
    EXPECT_EQ(in.getRoot(), 5);
}

TEST_F(SuperblockTest, SetFilePath_AllowsImmediateSave) {
    Superblock sb;
    sb.setFilePath(path);
    EXPECT_TRUE(sb.save());
}

TEST_F(SuperblockTest, SetFilePath_CanChangeTarget) {
    std::string p2 = fs_test::unique_path_in_temp("superblock2") + ".bin";
    Superblock sb;
    sb.totalBlocks = 1;
    sb.setFilePath(path);
    ASSERT_TRUE(sb.save());
    sb.setFilePath(p2);
    sb.totalBlocks = 2;
    ASSERT_TRUE(sb.save());
    Superblock a, b;
    ASSERT_TRUE(a.load(path));
    ASSERT_TRUE(b.load(p2));
    EXPECT_EQ(a.totalBlocks, 1u);
    EXPECT_EQ(b.totalBlocks, 2u);
    fs::remove(p2);
}

TEST_F(SuperblockTest, Print_DoesNotThrow) {
    Superblock sb;
    std::ostringstream sink;
    auto* old = std::cout.rdbuf(sink.rdbuf());
    sb.print();
    std::cout.rdbuf(old);
    EXPECT_FALSE(sink.str().empty());
}

TEST_F(SuperblockTest, Print_ContainsKeywords) {
    Superblock sb;
    sb.totalBlocks = 3;
    std::ostringstream sink;
    auto* old = std::cout.rdbuf(sink.rdbuf());
    sb.print();
    std::cout.rdbuf(old);
    EXPECT_NE(sink.str().find("totalBlocks"), std::string::npos);
}

TEST_F(SuperblockTest, SaveEmptyStrings_RoundTrip) {
    Superblock sb;
    sb.id = "";
    sb.systemId = "";
    ASSERT_TRUE(sb.save(path));
    Superblock in;
    ASSERT_TRUE(in.load(path));
    EXPECT_EQ(in.id, "");
    EXPECT_EQ(in.systemId, "");
}
