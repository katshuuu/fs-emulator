#include "fsemulator/MkdirCommand.h"
#include "fsemulator/VirtualSystem.h"
#include <iostream>

void MkdirCommand::execute(VirtualSystem& vfs, const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cout << "Укажите имя папки\n";
        return;
    }

    if (!vfs.createDirectory(args[0])) {
        std::cout << "Не удалось создать папку\n";
    }
}