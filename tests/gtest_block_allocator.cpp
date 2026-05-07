#include "fsemulator/BlockAllocator.h"
#include "test_helpers.h"

#include <gtest/gtest.h>

#include <filesystem>

namespace fs = std::filesystem;

class BlockAllocatorTest : public ::testing::Test {
protected:
    std::string bmpPath;

    void SetUp() override { bmpPath = fs_test::unique_path_in_temp("blkalloc_test") + ".map"; }
    void TearDown() override {
        std::error_code ec;
        fs::remove(bmpPath, ec);
    }
};

TEST_F(BlockAllocatorTest, AllocateBlock_FirstAlloc_ReturnsZero) {
    BlockAllocator b(4);
    EXPECT_EQ(b.allocateBlock(), 0);
    EXPECT_EQ(b.countFree(), 3u);
}

TEST_F(BlockAllocatorTest, AllocateBlock_Sequential_ReturnsIncreasingIndices) {
    BlockAllocator b(5);
    EXPECT_EQ(b.allocateBlock(), 0);
    EXPECT_EQ(b.allocateBlock(), 1);
    EXPECT_EQ(b.allocateBlock(), 2);
}

TEST_F(BlockAllocatorTest, AllocateBlock_WhenExhausted_ReturnsNegative) {
    BlockAllocator b(2);
    ASSERT_GE(b.allocateBlock(), 0);
    ASSERT_GE(b.allocateBlock(), 0);
    EXPECT_EQ(b.allocateBlock(), -1);
}

TEST_F(BlockAllocatorTest, AllocateBlock_AfterFree_ReusesLowestFree) {
    BlockAllocator b(4);
    int a = b.allocateBlock();
    int c = b.allocateBlock();
    ASSERT_GE(a, 0);
    ASSERT_GE(c, 0);
    ASSERT_TRUE(b.freeBlock(a));
    EXPECT_EQ(b.allocateBlock(), a);
}

TEST_F(BlockAllocatorTest, AllocateBlock_AfterPartialUse_KeepsCountConsistent) {
    BlockAllocator b(10);
    for (int i = 0; i < 5; ++i) ASSERT_GE(b.allocateBlock(), 0);
    EXPECT_EQ(b.countFree(), 5u);
}

TEST_F(BlockAllocatorTest, AllocateBlock_AfterSetTotal_ResetsAllFree) {
    BlockAllocator b(3);
    b.allocateBlock();
    b.setTotalBlocks(4);
    EXPECT_EQ(b.countFree(), 4u);
    EXPECT_EQ(b.allocateBlock(), 0);
}

TEST_F(BlockAllocatorTest, AllocateBlock_MultipleFreeThenAlloc_FillsGaps) {
    BlockAllocator b(5);
    int i0 = b.allocateBlock();
    int i1 = b.allocateBlock();
    int i2 = b.allocateBlock();
    ASSERT_TRUE(b.freeBlock(i1));
    ASSERT_TRUE(b.freeBlock(i0));
    EXPECT_EQ(b.allocateBlock(), 0);
    EXPECT_EQ(b.allocateBlock(), 1);
    (void)i2;
}

TEST_F(BlockAllocatorTest, FreeBlock_ValidUsed_ReturnsTrueAndMarksFree) {
    BlockAllocator b(3);
    int n = b.allocateBlock();
    ASSERT_FALSE(b.isBlockFree(n));
    EXPECT_TRUE(b.freeBlock(n));
    EXPECT_TRUE(b.isBlockFree(n));
}

TEST_F(BlockAllocatorTest, FreeBlock_AlreadyFree_ReturnsFalse) {
    BlockAllocator b(2);
    int n = b.allocateBlock();
    ASSERT_TRUE(b.freeBlock(n));
    EXPECT_FALSE(b.freeBlock(n));
}

TEST_F(BlockAllocatorTest, FreeBlock_OutOfRange_ReturnsFalse) {
    BlockAllocator b(2);
    EXPECT_FALSE(b.freeBlock(-1));
    EXPECT_FALSE(b.freeBlock(9999));
}

TEST_F(BlockAllocatorTest, FreeBlock_DoubleFreeSecondCallFails) {
    BlockAllocator b(2);
    int n = b.allocateBlock();
    ASSERT_TRUE(b.freeBlock(n));
    EXPECT_FALSE(b.freeBlock(n));
}

TEST_F(BlockAllocatorTest, FreeBlock_AfterAllAllocated_RestoresFullCount) {
    BlockAllocator b(3);
    int a = b.allocateBlock();
    int b2 = b.allocateBlock();
    int c = b.allocateBlock();
    ASSERT_TRUE(b.freeBlock(a));
    ASSERT_TRUE(b.freeBlock(b2));
    ASSERT_TRUE(b.freeBlock(c));
    EXPECT_EQ(b.countFree(), 3u);
}

TEST_F(BlockAllocatorTest, IsBlockFree_InitiallyAllTrueForEachIndex) {
    BlockAllocator b(4);
    for (int i = 0; i < 4; ++i) EXPECT_TRUE(b.isBlockFree(i));
}

TEST_F(BlockAllocatorTest, IsBlockFree_NegativeIndex_ReturnsFalse) {
    BlockAllocator b(2);
    EXPECT_FALSE(b.isBlockFree(-5));
}

TEST_F(BlockAllocatorTest, IsBlockFree_BeyondSize_ReturnsFalse) {
    BlockAllocator b(2);
    EXPECT_FALSE(b.isBlockFree(100));
}

TEST_F(BlockAllocatorTest, IsBlockFree_AfterAllocate_ReturnsFalse) {
    BlockAllocator b(3);
    int n = b.allocateBlock();
    EXPECT_FALSE(b.isBlockFree(n));
}

TEST_F(BlockAllocatorTest, IsBlockFree_AfterFree_ReturnsTrue) {
    BlockAllocator b(2);
    int n = b.allocateBlock();
    ASSERT_TRUE(b.freeBlock(n));
    EXPECT_TRUE(b.isBlockFree(n));
}

TEST_F(BlockAllocatorTest, CountFree_MatchesInitialTotal) {
    BlockAllocator b(7);
    EXPECT_EQ(b.countFree(), 7u);
}

TEST_F(BlockAllocatorTest, CountFree_DecrementsPerAllocation) {
    BlockAllocator b(5);
    b.allocateBlock();
    b.allocateBlock();
    EXPECT_EQ(b.countFree(), 3u);
}

TEST_F(BlockAllocatorTest, CountFree_AfterRestoreBitmap_MatchesVector) {
    BlockAllocator b(4);
    std::vector<bool> bmp{true, false, true, false};
    b.restoreBitmap(bmp);
    EXPECT_EQ(b.countFree(), 2u);
}

TEST_F(BlockAllocatorTest, CountFree_ZeroBlocks_IsZero) {
    BlockAllocator b(0);
    EXPECT_EQ(b.countFree(), 0u);
}

TEST_F(BlockAllocatorTest, SaveLoadBitmap_RoundTripPreservesState) {
    BlockAllocator b(5);
    b.allocateBlock();
    b.allocateBlock();
    b.setStoragePath(bmpPath);
    ASSERT_TRUE(b.saveBitmap());

    BlockAllocator loaded(0);
    loaded.setStoragePath(bmpPath);
    ASSERT_TRUE(loaded.loadBitmap());
    EXPECT_EQ(loaded.getBitmap(), b.getBitmap());
    EXPECT_EQ(loaded.countFree(), b.countFree());
}

TEST_F(BlockAllocatorTest, SaveBitmap_EmptyPath_ReturnsFalse) {
    BlockAllocator b(2);
    EXPECT_FALSE(b.saveBitmap());
}

TEST_F(BlockAllocatorTest, LoadBitmap_MissingFile_ReturnsFalse) {
    BlockAllocator b(0);
    b.setStoragePath(bmpPath + "_nope");
    EXPECT_FALSE(b.loadBitmap());
}

TEST_F(BlockAllocatorTest, SetStoragePath_AllowsSubsequentSave) {
    BlockAllocator b(1);
    b.setStoragePath(bmpPath);
    EXPECT_TRUE(b.saveBitmap());
    EXPECT_TRUE(fs::exists(bmpPath));
}

TEST_F(BlockAllocatorTest, GetBitmap_AfterRestore_MatchesInput) {
    BlockAllocator b(0);
    std::vector<bool> in{true, false, true};
    b.restoreBitmap(in);
    EXPECT_EQ(b.getBitmap(), in);
}

TEST_F(BlockAllocatorTest, RestoreBitmap_UpdatesTotalBlocks) {
    BlockAllocator b(2);
    std::vector<bool> big(12, true);
    b.restoreBitmap(big);
    EXPECT_EQ(b.getBitmap().size(), 12u);
    EXPECT_EQ(b.countFree(), 12u);
}
