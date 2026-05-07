#include "fsemulator/InodeAllocator.h"
#include "test_helpers.h"

#include <gtest/gtest.h>

#include <filesystem>

namespace fs = std::filesystem;

class InodeAllocatorTest : public ::testing::Test {
protected:
    std::string bmpPath;

    void SetUp() override { bmpPath = fs_test::unique_path_in_temp("inalloc_test") + ".map"; }
    void TearDown() override {
        std::error_code ec;
        fs::remove(bmpPath, ec);
    }
};

TEST_F(InodeAllocatorTest, AllocateIndex_First_ReturnsZero) {
    InodeAllocator a(4);
    EXPECT_EQ(a.allocateIndex(), 0);
    EXPECT_EQ(a.countFree(), 3u);
}

TEST_F(InodeAllocatorTest, AllocateIndex_Several_Sequential) {
    InodeAllocator a(5);
    EXPECT_EQ(a.allocateIndex(), 0);
    EXPECT_EQ(a.allocateIndex(), 1);
    EXPECT_EQ(a.allocateIndex(), 2);
}

TEST_F(InodeAllocatorTest, AllocateIndex_Exhausted_ReturnsNegative) {
    InodeAllocator a(2);
    ASSERT_GE(a.allocateIndex(), 0);
    ASSERT_GE(a.allocateIndex(), 0);
    EXPECT_EQ(a.allocateIndex(), -1);
}

TEST_F(InodeAllocatorTest, AllocateIndex_AfterFree_Reuses) {
    InodeAllocator a(4);
    int i = a.allocateIndex();
    ASSERT_TRUE(a.freeIndex(i));
    EXPECT_EQ(a.allocateIndex(), i);
}

TEST_F(InodeAllocatorTest, AllocateIndex_DecrementsFreeCount) {
    InodeAllocator a(10);
    for (int k = 0; k < 4; ++k) ASSERT_GE(a.allocateIndex(), 0);
    EXPECT_EQ(a.countFree(), 6u);
}

TEST_F(InodeAllocatorTest, AllocateIndex_AfterResize_AllAvailable) {
    InodeAllocator a(2);
    a.allocateIndex();
    a.setTotalInodes(5);
    EXPECT_EQ(a.countFree(), 5u);
}

TEST_F(InodeAllocatorTest, AllocateIndex_FillsFromStartAfterResetSize) {
    InodeAllocator a(3);
    a.allocateIndex();
    a.setTotalInodes(3);
    EXPECT_EQ(a.allocateIndex(), 0);
}

TEST_F(InodeAllocatorTest, FreeIndex_ValidUsed_Succeeds) {
    InodeAllocator a(3);
    int n = a.allocateIndex();
    ASSERT_TRUE(a.isUsed(n));
    EXPECT_TRUE(a.freeIndex(n));
    EXPECT_FALSE(a.isUsed(n));
}

TEST_F(InodeAllocatorTest, FreeIndex_DoubleFree_FailsSecond) {
    InodeAllocator a(2);
    int n = a.allocateIndex();
    ASSERT_TRUE(a.freeIndex(n));
    EXPECT_FALSE(a.freeIndex(n));
}

TEST_F(InodeAllocatorTest, FreeIndex_OutOfRange_False) {
    InodeAllocator a(2);
    EXPECT_FALSE(a.freeIndex(-1));
    EXPECT_FALSE(a.freeIndex(99));
}

TEST_F(InodeAllocatorTest, FreeIndex_FreeWhenAlreadyFree_False) {
    InodeAllocator a(2);
    EXPECT_FALSE(a.freeIndex(0));
}

TEST_F(InodeAllocatorTest, FreeIndex_RestoresCountToMax) {
    InodeAllocator a(3);
    int a0 = a.allocateIndex();
    int a1 = a.allocateIndex();
    int a2 = a.allocateIndex();
    ASSERT_TRUE(a.freeIndex(a0));
    ASSERT_TRUE(a.freeIndex(a1));
    ASSERT_TRUE(a.freeIndex(a2));
    EXPECT_EQ(a.countFree(), 3u);
}

TEST_F(InodeAllocatorTest, IsUsed_InitiallyFalseForAll) {
    InodeAllocator a(4);
    for (int i = 0; i < 4; ++i) EXPECT_FALSE(a.isUsed(i));
}

TEST_F(InodeAllocatorTest, IsUsed_Negative_False) {
    InodeAllocator a(2);
    EXPECT_FALSE(a.isUsed(-3));
}

TEST_F(InodeAllocatorTest, IsUsed_OffEnd_False) {
    InodeAllocator a(2);
    EXPECT_FALSE(a.isUsed(100));
}

TEST_F(InodeAllocatorTest, IsUsed_AfterAllocate_True) {
    InodeAllocator a(3);
    int n = a.allocateIndex();
    EXPECT_TRUE(a.isUsed(n));
}

TEST_F(InodeAllocatorTest, IsUsed_AfterFree_False) {
    InodeAllocator a(2);
    int n = a.allocateIndex();
    ASSERT_TRUE(a.freeIndex(n));
    EXPECT_FALSE(a.isUsed(n));
}

TEST_F(InodeAllocatorTest, SaveBitmap_EmptyPath_False) {
    InodeAllocator a(2);
    EXPECT_FALSE(a.saveBitmap());
}

TEST_F(InodeAllocatorTest, SaveLoad_RoundTrip) {
    InodeAllocator a(5);
    a.allocateIndex();
    a.allocateIndex();
    a.setStoragePath(bmpPath);
    ASSERT_TRUE(a.saveBitmap());

    InodeAllocator b(0);
    b.setStoragePath(bmpPath);
    ASSERT_TRUE(b.loadBitmap());
    EXPECT_EQ(b.getBitmap(), a.getBitmap());
}

TEST_F(InodeAllocatorTest, LoadBitmap_BadFile_False) {
    InodeAllocator a(0);
    a.setStoragePath(bmpPath + "_missing");
    EXPECT_FALSE(a.loadBitmap());
}

TEST_F(InodeAllocatorTest, SetStoragePath_ThenSave_CreatesFile) {
    InodeAllocator a(1);
    a.setStoragePath(bmpPath);
    ASSERT_TRUE(a.saveBitmap());
    EXPECT_TRUE(fs::exists(bmpPath));
}

TEST_F(InodeAllocatorTest, CountFree_InitialEqualsTotal) {
    InodeAllocator a(8);
    EXPECT_EQ(a.countFree(), 8u);
}

TEST_F(InodeAllocatorTest, CountFree_MatchesRestoreBitmap) {
    InodeAllocator a(0);
    std::vector<bool> v{false, true, false, true};
    a.restoreBitmap(v);
    EXPECT_EQ(a.countFree(), 2u);
}

TEST_F(InodeAllocatorTest, GetBitmap_MatchesAfterRestore) {
    InodeAllocator a(0);
    std::vector<bool> v{true, false};
    a.restoreBitmap(v);
    EXPECT_EQ(a.getBitmap(), v);
}

TEST_F(InodeAllocatorTest, SetTotalInodes_EmptyBitmap) {
    InodeAllocator a(0);
    a.setTotalInodes(0);
    EXPECT_EQ(a.countFree(), 0u);
}
