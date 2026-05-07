#include "fsemulator/BlockManager.h"
#include "test_helpers.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>

namespace fs = std::filesystem;

class BlockManagerTest : public ::testing::Test {
protected:
    std::string file;

    void SetUp() override { file = fs_test::unique_path_in_temp("blkman") + ".dat"; }
    void TearDown() override {
        std::error_code ec;
        fs::remove(file, ec);
    }
};

TEST_F(BlockManagerTest, AllocateBlock_ReturnsZeroFirst) {
    BlockManager m(4);
    EXPECT_EQ(m.allocateBlock(), 0u);
}

TEST_F(BlockManagerTest, AllocateBlock_SequentialIndices) {
    BlockManager m(5);
    EXPECT_EQ(m.allocateBlock(), 0u);
    EXPECT_EQ(m.allocateBlock(), 1u);
    EXPECT_EQ(m.allocateBlock(), 2u);
}

TEST_F(BlockManagerTest, AllocateBlock_WhenFull_ReturnsMaxUint32) {
    BlockManager m(2);
    m.allocateBlock();
    m.allocateBlock();
    EXPECT_EQ(m.allocateBlock(), UINT32_MAX);
}

TEST_F(BlockManagerTest, AllocateBlock_AfterFree_ReusesIndex) {
    BlockManager m(3);
    uint32_t a = m.allocateBlock();
    uint32_t b = m.allocateBlock();
    m.freeBlock(a);
    EXPECT_EQ(m.allocateBlock(), a);
    (void)b;
}

TEST_F(BlockManagerTest, AllocateBlock_SkipsAllocatedOnes) {
    BlockManager m(4);
    m.allocateBlock();  // 0
    m.allocateBlock();  // 1
    m.freeBlock(0);
    EXPECT_EQ(m.allocateBlock(), 0u);
}

TEST_F(BlockManagerTest, AllocateBlock_SingleBlock_System) {
    BlockManager m(1);
    EXPECT_EQ(m.allocateBlock(), 0u);
    EXPECT_EQ(m.allocateBlock(), UINT32_MAX);
}

TEST_F(BlockManagerTest, AllocateBlock_LargeBitmap_StartsAtZero) {
    BlockManager m(1000);
    EXPECT_EQ(m.allocateBlock(), 0u);
}

TEST_F(BlockManagerTest, FreeBlock_ValidUsed_MarksFree) {
    BlockManager m(2);
    uint32_t n = m.allocateBlock();
    ASSERT_FALSE(m.isFree(n));
    m.freeBlock(n);
    EXPECT_TRUE(m.isFree(n));
}

TEST_F(BlockManagerTest, FreeBlock_OutOfRange_NoThrowAndSafe) {
    BlockManager m(2);
    m.freeBlock(99);
    EXPECT_EQ(m.countFree(), 2u);
}

TEST_F(BlockManagerTest, FreeBlock_AlreadyFree_RemainsFree) {
    BlockManager m(1);
    uint32_t n = m.allocateBlock();
    m.freeBlock(n);
    m.freeBlock(n);
    EXPECT_TRUE(m.isFree(n));
}

TEST_F(BlockManagerTest, FreeBlock_IndexZero_Works) {
    BlockManager m(1);
    ASSERT_EQ(m.allocateBlock(), 0u);
    m.freeBlock(0);
    EXPECT_TRUE(m.isFree(0u));
}

TEST_F(BlockManagerTest, FreeBlock_HighIndex_WithinRange) {
    BlockManager m(10);
    uint32_t n = 9;
    m.freeBlock(n);
    EXPECT_TRUE(m.isFree(n));
}

TEST_F(BlockManagerTest, IsFree_InitiallyAllTrue) {
    BlockManager m(3);
    EXPECT_TRUE(m.isFree(0));
    EXPECT_TRUE(m.isFree(1));
    EXPECT_TRUE(m.isFree(2));
}

TEST_F(BlockManagerTest, IsFree_BeyondEnd_False) {
    BlockManager m(2);
    EXPECT_FALSE(m.isFree(999));
}

TEST_F(BlockManagerTest, IsFree_AfterAllocate_False) {
    BlockManager m(2);
    uint32_t k = m.allocateBlock();
    EXPECT_FALSE(m.isFree(k));
}

TEST_F(BlockManagerTest, CountFree_MatchesInitial) {
    BlockManager m(6);
    EXPECT_EQ(m.countFree(), 6u);
}

TEST_F(BlockManagerTest, CountFree_DecrementsOnAlloc) {
    BlockManager m(4);
    m.allocateBlock();
    m.allocateBlock();
    EXPECT_EQ(m.countFree(), 2u);
}

TEST_F(BlockManagerTest, CountFree_AfterRestoreBitmap) {
    BlockManager m(0);
    std::vector<bool> bmp{true, false, true};
    m.restoreBitmap(bmp);
    EXPECT_EQ(m.countFree(), 2u);
}

TEST_F(BlockManagerTest, GetBitmap_ReflectsInternalState) {
    BlockManager m(2);
    m.allocateBlock();
    const auto& g = m.getBitmap();
    ASSERT_EQ(g.size(), 2u);
    EXPECT_FALSE(g[0]);
    EXPECT_TRUE(g[1]);
}

TEST_F(BlockManagerTest, RestoreBitmap_ReplacesState) {
    BlockManager m(2);
    std::vector<bool> allFalse(3, false);
    m.restoreBitmap(allFalse);
    EXPECT_EQ(m.countFree(), 0u);
}

TEST_F(BlockManagerTest, Save_AppendsBitsToFile) {
    BlockManager m(2);
    ASSERT_TRUE(m.save(file));
    ASSERT_TRUE(m.save(file));
    auto sz = fs::file_size(file);
    EXPECT_GT(sz, 0u);
}

TEST_F(BlockManagerTest, Save_InvalidPath_ReturnsFalse) {
    BlockManager m(1);
#if defined(_WIN32)
    EXPECT_FALSE(m.save("Z:\\no\\such\\path\\x.dat"));
#else
    EXPECT_FALSE(m.save("/proc/this_path_should_not_exist_wxyz_12345/blk"));
#endif
}
