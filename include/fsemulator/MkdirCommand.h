#pragma once
#include "fsemulator/Command.h"

class MkdirCommand : public Command {
public:
    void execute(VirtualSystem& vfs, const std::vector<std::string>& args) override;
};