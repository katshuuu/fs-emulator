#pragma once
#include <string>
#include <vector>

class VirtualSystem;

class Command {
public:
    virtual ~Command() = default;
    virtual void execute(VirtualSystem& vfs, const std::vector<std::string>& args) = 0;
};