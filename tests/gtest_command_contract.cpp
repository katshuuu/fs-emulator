#include "fsemulator/Command.h"
#include "fsemulator/VirtualSystem.h"

#include "test_helpers.h"

#include <gtest/gtest.h>

#include <string>
#include <type_traits>
#include <vector>

namespace {

class ProbeCommand final : public Command {
public:
    bool called = false;
    VirtualSystem* seenVfs = nullptr;
    std::vector<std::string> seenArgs;

    void execute(VirtualSystem& vfs, const std::vector<std::string>& args) override {
        called = true;
        seenVfs = &vfs;
        seenArgs = args;
    }
};

}  // namespace

TEST(CommandContractTest, InterfaceIsPolymorphic) {
    EXPECT_TRUE(std::is_polymorphic<Command>::value);
}

TEST(CommandContractTest, ExecuteViaBasePointer_CallsOverride) {
    ProbeCommand derived;
    Command* base = &derived;
    VirtualSystem vfs;
    const std::string disk = fs_test::unique_path_in_temp("cmd_contract");
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    base->execute(vfs, {"mkdir", "x"});
    EXPECT_TRUE(derived.called);
    fs_test::cleanup_disk_family(disk);
}

TEST(CommandContractTest, ExecuteReceivesSameVirtualSystemReference) {
    ProbeCommand derived;
    VirtualSystem vfs;
    const std::string disk = fs_test::unique_path_in_temp("cmd_contract_ref");
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    derived.execute(vfs, {"a"});
    EXPECT_EQ(derived.seenVfs, &vfs);
    fs_test::cleanup_disk_family(disk);
}

TEST(CommandContractTest, ExecuteForwardsArgumentsWithoutModification) {
    ProbeCommand derived;
    VirtualSystem vfs;
    const std::string disk = fs_test::unique_path_in_temp("cmd_contract_args");
    ASSERT_TRUE(vfs.createNewWithSize(disk, 65536, 4096));
    std::vector<std::string> args{"arg0", "arg1", "arg2"};
    derived.execute(vfs, args);
    EXPECT_EQ(derived.seenArgs, args);
    fs_test::cleanup_disk_family(disk);
}

TEST(CommandContractTest, BasePointerDestructionUsesVirtualDestructor) {
    bool destroyed = false;
    class LocalCommand final : public Command {
    public:
        explicit LocalCommand(bool* flag) : flag_(flag) {}
        ~LocalCommand() override {
            if (flag_ != nullptr) {
                *flag_ = true;
            }
        }
        void execute(VirtualSystem&, const std::vector<std::string>&) override {}

    private:
        bool* flag_ = nullptr;
    };

    Command* ptr = new LocalCommand(&destroyed);
    delete ptr;
    EXPECT_TRUE(destroyed);
}
