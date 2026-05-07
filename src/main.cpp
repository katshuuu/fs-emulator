#include "fsemulator/VirtualSystem.h"
#include "fsemulator/MkdirCommand.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
#include <sstream>

int main() {
    VirtualSystem vfs;
    std::string line;

    std::cout << "========================================\n";
    std::cout << "   FS-Emulator — Эмулятор ФС в одном файле\n";
    std::cout << "========================================\n";
    std::cout << "Введите 'help' для списка команд.\n\n";

    while (true) {
        std::cout << "fsemu> ";
        std::getline(std::cin, line);

        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "exit" || cmd == "quit" || cmd == "выход") {
            std::cout << "До свидания!\n";
            break;
        }
        else if (cmd == "help" || cmd == "?") {
            std::cout << "Доступные команды:\n";
            std::cout << "  create <имя> <размерМБ>   — создать новый образ\n";
            std::cout << "  open <имя>                — открыть существующий образ\n";
            std::cout << "  close                     — закрыть образ\n";
            std::cout << "  ls                        — показать содержимое\n";
            std::cout << "  mkdir <имя>               — создать папку\n";
            std::cout << "  touch <имя>               — создать пустой файл\n";
            std::cout << "  import <hostPath> [имя]   — импортировать файл в образ\n";
            std::cout << "  export <имя> <hostPath>   — экспортировать файл из образа\n";
            std::cout << "  rm <имя>                  — удалить файл\n";
            std::cout << "  rmdir <имя>               — удалить пустую папку\n";
            std::cout << "  cd <путь>                 — перейти в директорию\n";
            std::cout << "  pwd                       — показать текущую директорию\n";
            std::cout << "  info                      — информация о диске\n";
            std::cout << "  help / ?                  — эта справка\n";
            std::cout << "  exit / quit               — выход\n";
        }
        else if (cmd == "create") {
            std::string name;
            size_t sizeMB = 10;
            iss >> name >> sizeMB;
            if (name.empty()) name = "disk.fs";
            vfs.createNewWithSize(name, sizeMB * 1024 * 1024, 4096);
        }
        else if (cmd == "open") {
            std::string name;
            iss >> name;
            if (!name.empty()) vfs.open(name);
            else std::cout << "Укажите имя файла-образа\n";
        }
        else if (cmd == "close") {
            vfs.close();
        }
        else if (cmd == "ls") {
            auto list = vfs.list(vfs.getInfo().currentDirectory);
            if (list.empty()) std::cout << "(пусто)\n";
            else for (const auto& s : list) std::cout << "  " << s << "\n";
        }
        else if (cmd == "mkdir") {
            std::string name;
            iss >> name;
            if (!name.empty()) vfs.createDirectory(name);
            else std::cout << "Укажите имя папки\n";
        }
        else if (cmd == "touch") {
            std::string name;
            iss >> name;
            if (!name.empty()) vfs.createFile(name);
            else std::cout << "Укажите имя файла\n";
        }
        else if (cmd == "import") {
            std::string hostPath;
            std::string name;
            iss >> hostPath >> name;
            if (hostPath.empty()) {
                std::cout << "Укажите путь к файлу на хосте\n";
            } else {
                std::ifstream in(hostPath, std::ios::binary);
                if (!in) {
                    std::cout << "Не удалось открыть файл хоста\n";
                    continue;
                }
                std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                if (name.empty()) {
                    size_t slash = hostPath.find_last_of("/\\");
                    name = (slash == std::string::npos) ? hostPath : hostPath.substr(slash + 1);
                }
                std::string cwd = vfs.getInfo().currentDirectory;
                std::string targetPath = (name.size() > 0 && name[0] == '/') ? name : ((cwd == "/") ? ("/" + name) : (cwd + "/" + name));
                if (!vfs.createFile(targetPath) || !vfs.getRootDirectory().writeFile(targetPath, data)) {
                    std::cout << "Импорт не выполнен\n";
                }
            }
        }
        else if (cmd == "export") {
            std::string name;
            std::string hostPath;
            iss >> name >> hostPath;
            if (name.empty() || hostPath.empty()) {
                std::cout << "Использование: export <имя> <путь>\n";
            } else {
                std::string cwd = vfs.getInfo().currentDirectory;
                std::string sourcePath = (name.size() > 0 && name[0] == '/') ? name : ((cwd == "/") ? ("/" + name) : (cwd + "/" + name));
                std::vector<uint8_t> data;
                if (!vfs.getRootDirectory().readFile(sourcePath, data)) {
                    std::cout << "Экспорт не выполнен\n";
                    continue;
                }
                std::ofstream out(hostPath, std::ios::binary | std::ios::trunc);
                if (!out) {
                    std::cout << "Экспорт не выполнен\n";
                    continue;
                }
                if (!data.empty()) {
                    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
                }
            }
        }
        else if (cmd == "rm") {
            std::string name;
            iss >> name;
            if (name.empty()) {
                std::cout << "Укажите имя файла\n";
            } else if (!vfs.remove(name)) {
                std::cout << "Удалить файл не удалось\n";
            }
        }
        else if (cmd == "rmdir") {
            std::string name;
            iss >> name;
            if (name.empty()) {
                std::cout << "Укажите имя папки\n";
            } else if (!vfs.remove(name)) {
                std::cout << "Удалить папку не удалось (возможно, она не пуста)\n";
            }
        }
        else if (cmd == "cd") {
            std::string path;
            iss >> path;
            if (path.empty()) {
                std::cout << "Укажите путь\n";
            } else if (!vfs.navigate(path)) {
                std::cout << "Переход не выполнен\n";
            }
        }
        else if (cmd == "pwd") {
            std::cout << vfs.getInfo().currentDirectory << "\n";
        }
        else if (cmd == "info") {
            vfs.printInfo();
        }
        else {
            std::cout << "Неизвестная команда. Введите 'help'\n";
        }
    }

    return 0;
}