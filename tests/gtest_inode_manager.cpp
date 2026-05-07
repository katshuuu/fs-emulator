#include "fsemulator/InodeManager.h"
#include "test_helpers.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>

namespace fs = std::filesystem;

class InodeManagerTest : public ::testing::Test {
protected:
    std::string file;

    void SetUp() override { file = fs_test::unique_path_in_temp("inodeman") + ".dat"; }
    void TearDown() override {
        std::error_code ec;
        fs::remove(file, ec);
    }
};

TEST_F(InodeManagerTest, AllocateInode_FirstIsZero) {
    InodeManager m(3);
    EXPECT_EQ(m.allocateInode(), 0u);
}

TEST_F(InodeManagerTest, AllocateInode_SeveralSequential) {
    InodeManager m(5);
    EXPECT_EQ(m.allocateInode(), 0u);
    EXPECT_EQ(m.allocateInode(), 1u);
    EXPECT_EQ(m.allocateInode(), 2u);
}

TEST_F(InodeManagerTest, AllocateInode_Exhausted_ReturnsMax) {
    InodeManager m(2);
    m.allocateInode();
    m.allocateInode();
    EXPECT_EQ(m.allocateInode(), UINT32_MAX);
}

TEST_F(InodeManagerTest, AllocateInode_AfterFree_Reuses) {
    InodeManager m(3);
    uint32_t a = m.allocateInode();
    m.allocateInode();
    m.freeInode(a);
    EXPECT_EQ(m.allocateInode(), a);
}

TEST_F(InodeManagerTest, AllocateInode_FillsSmallestGap) {
    InodeManager m(4);
    m.allocateInode();
    m.allocateInode();
    m.freeInode(0);
    EXPECT_EQ(m.allocateInode(), 0u);
}

TEST_F(InodeManagerTest, AllocateInode_SmallPool) {
    InodeManager m(1);
    EXPECT_EQ(m.allocateInode(), 0u);
    EXPECT_EQ(m.allocateInode(), UINT32_MAX);
}

TEST_F(InodeManagerTest, AllocateInode_ManyEntries) {
    InodeManager m(100);
    for (uint32_t i = 0; i < 50; ++i) EXPECT_EQ(m.allocateInode(), i);
}

TEST_F(InodeManagerTest, FreeInode_UsedBecomesAvailable) {
    InodeManager m(2);
    uint32_t k = m.allocateInode();
    ASSERT_TRUE(m.isUsed(k));
    m.freeInode(k);
    EXPECT_FALSE(m.isUsed(k));
}

TEST_F(InodeManagerTest, FreeInode_OutOfRange_Ignored) {
    InodeManager m(2);
    m.freeInode(9999);
    EXPECT_EQ(m.allocateInode(), 0u);
}

TEST_F(InodeManagerTest, FreeInode_DoubleFree_AllowsIsUsedFalse) {
    InodeManager m(1);
    uint32_t k = m.allocateInode();
    m.freeInode(k);
    m.freeInode(k);
    EXPECT_FALSE(m.isUsed(k));
}

TEST_F(InodeManagerTest, FreeInode_TracksMultiple) {
    InodeManager m(3);
    auto a = m.allocateInode();
    auto b = m.allocateInode();
    m.freeInode(a);
    m.freeInode(b);
    EXPECT_FALSE(m.isUsed(a));
    EXPECT_FALSE(m.isUsed(b));
}

TEST_F(InodeManagerTest, IsUsed_InitiallyFalse) {
    InodeManager m(4);
    for (uint32_t i = 0; i < 4; ++i) EXPECT_FALSE(m.isUsed(i));
}

TEST_F(InodeManagerTest, IsUsed_InvalidIndex_False) {
    InodeManager m(2);
    EXPECT_FALSE(m.isUsed(999));
}

TEST_F(InodeManagerTest, IsUsed_AfterAllocate_True) {
    InodeManager m(2);
    uint32_t x = m.allocateInode();
    EXPECT_TRUE(m.isUsed(x));
}

TEST_F(InodeManagerTest, GetMap_EqualsInternal) {
    InodeManager m(2);
    m.allocateInode();
    const auto& mp = m.getMap();
    ASSERT_EQ(mp.size(), 2u);
    EXPECT_FALSE(mp[0]);
}

TEST_F(InodeManagerTest, RestoreMap_AppliesExternalVector) {
    InodeManager m(0);
    std::vector<bool> v{false, true, false};
    m.restoreMap(v);
    EXPECT_TRUE(m.isUsed(0));
    EXPECT_FALSE(m.isUsed(1));
    EXPECT_TRUE(m.isUsed(2));
}

TEST_F(InodeManagerTest, Save_CreatesOutput) {
    InodeManager m(2);
    ASSERT_TRUE(m.save(file));
    EXPECT_GT(fs::file_size(file), 0u);
}

TEST_F(InodeManagerTest, Save_FailOnBadPath) {
    InodeManager m(1);
#if defined(_WIN32)
    EXPECT_FALSE(m.save("Z:\\bad\\path.bin"));
#else
    EXPECT_FALSE(m.save("/proc/nonexistent_inode_map_123.bin"));
#endif
}
