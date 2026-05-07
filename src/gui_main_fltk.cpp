#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Window.H>
#include <FL/fl_ask.H>

#include "fsemulator/VirtualSystem.h"

#include <fstream>
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace {
static Fl_Color kBackground = fl_rgb_color(0x1C, 0x1C, 0x22);
static Fl_Color kCard = fl_rgb_color(0x23, 0x23, 0x29);
static Fl_Color kSidebar = fl_rgb_color(0x1F, 0x1F, 0x25);
static Fl_Color kPrimary = fl_rgb_color(0x5C, 0x9C, 0xE6);
static Fl_Color kText = fl_rgb_color(0xF2, 0xF2, 0xF2);
static Fl_Color kMuted = fl_rgb_color(0x99, 0x99, 0xA3);
static Fl_Color kDanger = fl_rgb_color(0xD9, 0x4D, 0x4D);
static Fl_Color kSelection = fl_rgb_color(0x2C, 0x3F, 0x57);

struct DiskImageItem {
    std::string path;
    std::string name;
    int sizeMB = 0;
};

static std::string basenameOf(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    return (pos == std::string::npos) ? path : path.substr(pos + 1);
}

static std::string resolvePath(const std::string& raw) {
    if (raw.empty()) return raw;
    if (raw[0] == '/') return raw;
    if (raw[0] == '~') {
        const char* home = std::getenv("HOME");
        if (!home) return raw.substr(1);
        if (raw.size() == 1) return std::string(home);
        if (raw[1] == '/') return std::string(home) + raw.substr(1);
    }
    const char* home = std::getenv("HOME");
    if (!home) return raw;
    return std::string(home) + "/" + raw;
}

static std::string nowTime() {
    time_t t = time(nullptr);
    tm local{};
#if defined(_WIN32)
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    std::ostringstream out;
    out << std::setfill('0') << std::setw(2) << local.tm_hour << ":"
        << std::setfill('0') << std::setw(2) << local.tm_min << ":"
        << std::setfill('0') << std::setw(2) << local.tm_sec;
    return out.str();
}

static std::string todayDate() {
    time_t t = time(nullptr);
    tm local{};
#if defined(_WIN32)
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    std::ostringstream out;
    out << (local.tm_year + 1900) << "-"
        << std::setfill('0') << std::setw(2) << (local.tm_mon + 1) << "-"
        << std::setfill('0') << std::setw(2) << local.tm_mday;
    return out.str();
}

static std::string formatSizeBytes(size_t bytes) {
    if (bytes < 1024) return std::to_string(bytes) + " B";
    if (bytes < 1024 * 1024) {
        std::ostringstream out;
        out << std::fixed << std::setprecision(1) << (static_cast<double>(bytes) / 1024.0) << " KB";
        return out.str();
    }
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << (static_cast<double>(bytes) / (1024.0 * 1024.0)) << " MB";
    return out.str();
}
}  // namespace

class FltkGuiApp {
public:
    FltkGuiApp() { buildUi(); }
    int run() {
        window_->show();
        log("Графический интерфейс готов.");
        return Fl::run();
    }

private:
    Fl_Window* window_ = nullptr;
    Fl_Hold_Browser* diskList_ = nullptr;
    Fl_Hold_Browser* fileList_ = nullptr;
    Fl_Hold_Browser* logList_ = nullptr;
    Fl_Group* logContainer_ = nullptr;
    Fl_Box* emptyState_ = nullptr;
    Fl_Input* breadcrumbInput_ = nullptr;
    Fl_Window* guideWindow_ = nullptr;
    Fl_Text_Buffer* guideBuffer_ = nullptr;

    std::vector<DiskImageItem> images_;
    std::vector<std::string> entries_;
    VirtualSystem vfs_;
    bool logCollapsed_ = false;

    static void styleActionButton(Fl_Button* btn, Fl_Color bg = kCard, Fl_Color fg = kText) {
        btn->box(FL_FLAT_BOX);
        btn->down_box(FL_FLAT_BOX);
        btn->color(bg);
        btn->selection_color(kSelection);
        btn->labelcolor(fg);
    }

    static void styleOutlinedButton(Fl_Button* btn, Fl_Color fg = kText) {
        btn->box(FL_BORDER_BOX);
        btn->down_box(FL_BORDER_BOX);
        btn->color(kCard);
        btn->selection_color(kSelection);
        btn->labelcolor(fg);
    }

    void showGuideWindow() {
        if (!guideWindow_) {
            guideWindow_ = new Fl_Window(900, 680, "Руководство по GUI");
            guideWindow_->color(kBackground);

            auto* text = new Fl_Text_Display(16, 16, 868, 612);
            text->box(FL_BORDER_BOX);
            text->color(kCard);
            text->textcolor(kText);
            text->textfont(FL_HELVETICA);
            text->textsize(14);
            guideBuffer_ = new Fl_Text_Buffer();
            text->buffer(guideBuffer_);

            auto* closeBtn = new Fl_Button(764, 638, 120, 28, "Закрыть");
            styleActionButton(closeBtn);
            closeBtn->callback([](Fl_Widget*, void* data) {
                static_cast<Fl_Window*>(data)->hide();
            }, guideWindow_);

            guideWindow_->end();
        }

        const std::string guide = R"(FS-Emulator GUI — подробное руководство

1. Назначение интерфейса
Графический интерфейс предназначен для управления виртуальной файловой системой внутри файла-образа.
Через GUI можно создавать/открывать образ, работать с файлами и папками, выполнять импорт/экспорт,
навигацию по директориям и отслеживать результаты действий в журнале операций.

2. Структура окна
- Левая панель: "Образы диска"
- Верхняя панель действий: кнопки управления объектами
- Навигационная строка: "Корень", текущий путь, "Вверх"
- Центральная таблица: "Имя / Размер / Дата"
- Нижняя панель: "Журнал операций"

3. Левая панель: Образы диска
- Кнопка "+ Создать"
  Создает новый файл-образ.
  После нажатия запрашиваются:
    * Имя образа
    * Размер (МБ)

- Кнопка "Открыть"
  Открывает существующий образ по указанному пути.
  После успешного открытия текущий образ становится активным.

- Список образов
  Показывает созданные/открытые образы в текущем сеансе.
  Нажатие по элементу переключает активный образ.

- Кнопка "Настройки"
  Открывает это подробное руководство по GUI.

4. Верхняя панель действий
- Кнопка "+ Новый"
  Выпадающее меню:
    * "Новая папка" — создание директории в текущем каталоге
    * "Новый файл" — создание пустого файла в текущем каталоге

- Кнопка "Импорт"
  Импортирует файл с хостовой ОС в текущую директорию виртуальной ФС.
  Запрашиваются:
    * Путь к файлу хоста
    * Имя внутри виртуальной ФС (опционально)

- Кнопка "Экспорт"
  Экспортирует выбранный файл из виртуальной ФС на хост.
  Требует, чтобы в таблице был выбран именно файл.
  Запрашивается путь назначения на хостовой ОС.

- Кнопка "Удалить"
  Удаляет выбранную запись (файл или директорию) после подтверждения.
  Для директории действуют ограничения файловой системы (например, удаление непустой папки может быть запрещено).

- Кнопка "Обновить" (иконка справа)
  Перечитывает содержимое текущей директории и обновляет таблицу.

5. Навигация по директориям
- Кнопка "Корень"
  Переход в корневую директорию "/".

- Поле пути (только чтение)
  Показывает текущий путь в виртуальной ФС.

- Кнопка "Вверх"
  Переход в родительскую директорию ("..").

6. Центральная таблица файлов
Таблица содержит колонки:
- Имя: иконка + имя файла/папки
- Размер: размер файла (для папок отображается "—")
- Дата: дата отображения записи в списке

Действия в таблице:
- Одиночный клик: выбор записи
- Двойной клик по папке: вход в папку

7. Журнал операций
- Заголовок "Журнал операций"
  Нажатие сворачивает/разворачивает панель журнала.

- Кнопка "x"
  Полностью очищает журнал.

- Содержимое
  Каждая операция пишет строку вида "[чч:мм:сс] сообщение":
  создание, открытие, навигация, импорт, экспорт, удаление, ошибки.

8. Типовой порядок работы
1) Нажмите "+ Создать" (или "Открыть")
2) Создайте папки/файлы через "+ Новый"
3) Используйте "Импорт"/"Экспорт" для обмена файлами с хостом
4) Перемещайтесь по каталогам через "Корень", "Вверх" и двойной клик по папкам
5) При необходимости удаляйте записи кнопкой "Удалить"
6) Контролируйте результат по "Журналу операций"

9. Диагностика типичных ситуаций
- "Сначала выберите файл."
  Попытка экспорта без выбора файла.

- "Сначала выберите запись."
  Попытка удаления без выделенного элемента.

- "Не удалось открыть файл хоста."
  Неверный путь импорта или недоступен файл на хосте.

- "Переход не выполнен"
  Неверный путь или отсутствует доступная директория назначения.
)";
        guideBuffer_->text(guide.c_str());
        guideWindow_->show();
        guideWindow_->take_focus();
    }

    void buildUi() {
        Fl::scheme("gtk+");
        window_ = new Fl_Window(1200, 700, "FS-Emulator GUI");
        window_->color(kBackground);

        Fl_Group* sidebar = new Fl_Group(0, 0, 220, 700);
        sidebar->box(FL_FLAT_BOX);
        sidebar->color(kSidebar);
        auto* title = new Fl_Box(16, 14, 188, 24, "@-1+27fd Образы диска");
        title->labelcolor(kPrimary);
        auto* createDisk = new Fl_Button(12, 46, 96, 28, "+ Создать");
        auto* openDisk = new Fl_Button(112, 46, 96, 28, "@fileopen Открыть");
        diskList_ = new Fl_Hold_Browser(12, 86, 196, 560);
        diskList_->textsize(13);
        diskList_->box(FL_FLAT_BOX);
        diskList_->color(kSidebar);
        diskList_->textcolor(kText);
        diskList_->selection_color(kSelection);
        auto* settings = new Fl_Button(12, 658, 196, 30, "@#-1+22c2 Настройки");
        sidebar->end();

        Fl_Group* mainArea = new Fl_Group(220, 0, 980, 700);

        Fl_Group* toolbar = new Fl_Group(220, 0, 980, 42);
        toolbar->box(FL_FLAT_BOX);
        toolbar->color(kCard);
        auto* newBtn = new Fl_Button(240, 7, 180, 28, "+ Новый");
        // Three outlined action buttons placed with equal edge/gap spacing.
        auto* importBtn = new Fl_Button(452, 7, 180, 28, "Импорт");
        auto* exportBtn = new Fl_Button(664, 7, 180, 28, "Экспорт");
        auto* deleteBtn = new Fl_Button(876, 7, 180, 28, "Удалить");
        auto* refreshBtn = new Fl_Button(1156, 7, 32, 28, "@refresh");
        toolbar->end();

        Fl_Group* breadcrumb = new Fl_Group(220, 42, 980, 36);
        breadcrumb->box(FL_FLAT_BOX);
        breadcrumb->color(kCard);
        auto* rootBtn = new Fl_Button(232, 47, 72, 24, "Корень");
        breadcrumbInput_ = new Fl_Input(314, 47, 798, 24);
        breadcrumbInput_->readonly(1);
        breadcrumbInput_->box(FL_FLAT_BOX);
        breadcrumbInput_->color(kCard);
        breadcrumbInput_->textcolor(kMuted);
        auto* upBtn = new Fl_Button(1120, 47, 68, 24, "Вверх");
        breadcrumb->end();

        fileList_ = new Fl_Hold_Browser(232, 84, 956, 436);
        fileList_->textsize(14);
        fileList_->box(FL_FLAT_BOX);
        fileList_->color(kBackground);
        fileList_->textcolor(kText);
        fileList_->selection_color(kSelection);
        fileList_->column_char('\t');
        static int fileColumns[] = {560, 150, 220, 0};  // Name | Size | Date
        fileList_->column_widths(fileColumns);

        logContainer_ = new Fl_Group(220, 526, 980, 174);
        logContainer_->box(FL_FLAT_BOX);
        logContainer_->color(kCard);
        auto* toggleLog = new Fl_Button(232, 534, 180, 24, "v Журнал операций");
        auto* clearLog = new Fl_Button(1144, 534, 44, 24, "x");
        logList_ = new Fl_Hold_Browser(232, 564, 956, 126);
        logList_->textfont(FL_COURIER);
        logList_->textsize(12);
        logList_->box(FL_FLAT_BOX);
        logList_->color(kBackground);
        logList_->textcolor(kMuted);
        logList_->selection_color(kSelection);
        logContainer_->end();

        emptyState_ = new Fl_Box(232, 84, 956, 606,
                                 "@-1+27fd\nОбраз диска не открыт\nСоздайте новый или откройте существующий образ");
        emptyState_->labelsize(22);
        emptyState_->labelcolor(kMuted);
        emptyState_->hide();

        mainArea->end();

        createDisk->callback(cbCreateImage, this);
        openDisk->callback(cbOpenImage, this);
        settings->callback(cbSettings, this);
        newBtn->callback(cbNewMenu, this);
        importBtn->callback(cbImport, this);
        exportBtn->callback(cbExport, this);
        deleteBtn->callback(cbDelete, this);
        refreshBtn->callback(cbRefresh, this);
        rootBtn->callback(cbGoRoot, this);
        upBtn->callback(cbGoUp, this);
        toggleLog->callback(cbToggleLog, this);
        clearLog->callback(cbClearLog, this);
        diskList_->callback(cbSelectDisk, this);
        fileList_->callback(cbSelectFile, this);
        fileList_->when(FL_WHEN_RELEASE | FL_WHEN_ENTER_KEY_ALWAYS);

        styleActionButton(createDisk);
        styleActionButton(openDisk);
        styleActionButton(settings, kSidebar, kMuted);
        styleOutlinedButton(importBtn);
        styleOutlinedButton(exportBtn);
        styleOutlinedButton(deleteBtn, kDanger);
        styleActionButton(refreshBtn);
        styleActionButton(rootBtn);
        styleActionButton(upBtn);
        styleActionButton(toggleLog, kCard, kMuted);
        styleActionButton(clearLog, kCard, kMuted);
        styleOutlinedButton(newBtn);

        window_->resizable(mainArea);
        window_->end();
        syncUiState();
    }

    bool hasMountedImage() const { return vfs_.getInfo().isMounted; }

    void syncUiState() {
        if (hasMountedImage()) {
            emptyState_->hide();
            fileList_->show();
            refreshFiles();
        } else {
            fileList_->hide();
            emptyState_->show();
            breadcrumbInput_->value("/");
        }
        window_->redraw();
    }

    void refreshFiles() {
        if (!hasMountedImage()) return;
        fileList_->clear();
        fileList_->add("Имя\tРазмер\tДата");
        entries_ = vfs_.list(vfs_.getInfo().currentDirectory);
        const std::string currentDir = vfs_.getInfo().currentDirectory;
        const std::string date = todayDate();
        for (const std::string& e : entries_) {
            bool dir = !e.empty() && e.back() == '/';
            std::string name = e;
            if (!name.empty() && name.back() == '/') name.pop_back();
            std::string fullPath = (name.empty() || name[0] == '/') ? name
                                : ((currentDir == "/") ? "/" + name : currentDir + "/" + name);
            Inode inode = vfs_.getRootDirectory().findGet(fullPath);
            std::string size = dir ? "—" : formatSizeBytes(static_cast<size_t>(inode.sizeBytes));
            std::string row = std::string(dir ? "@#-1+1f4c1 " : "@#-1+1f4c4 ") + name + "\t" + size + "\t" + date;
            fileList_->add(row.c_str());
        }
        breadcrumbInput_->value(vfs_.getInfo().currentDirectory.c_str());
        log("Переход в директорию: " + vfs_.getInfo().currentDirectory);
    }

    void refreshDiskList() {
        diskList_->clear();
        for (const auto& image : images_) {
            std::ostringstream line;
            line << image.name << "  (" << image.sizeMB << " MB)";
            diskList_->add(line.str().c_str());
        }
    }

    void log(const std::string& msg) { logList_->add(("[" + nowTime() + "] " + msg).c_str()); }

    std::string selectedEntryName() const {
        int row = fileList_->value();
        if (row <= 1 || (row - 1) > static_cast<int>(entries_.size())) return {};
        std::string name = entries_[static_cast<size_t>(row - 2)];
        if (!name.empty() && name.back() == '/') name.pop_back();
        return name;
    }

    bool selectedEntryIsDirectory() const {
        int row = fileList_->value();
        if (row <= 1 || (row - 1) > static_cast<int>(entries_.size())) return false;
        const std::string& name = entries_[static_cast<size_t>(row - 2)];
        return !name.empty() && name.back() == '/';
    }

    static void cbCreateImage(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        const char* name = fl_input("Имя образа:", "disk.fs");
        if (!name || std::string(name).empty()) return;
        const char* sizeRaw = fl_input("Размер (МБ):", "10");
        int sizeMB = sizeRaw ? std::max(1, atoi(sizeRaw)) : 10;
        const std::string imagePath = resolvePath(name);
        if (!self->vfs_.createNewWithSize(imagePath, static_cast<size_t>(sizeMB) * 1024 * 1024, 4096)) {
            fl_alert("Не удалось создать образ.");
            self->log("Не удалось создать образ");
            return;
        }
        self->images_.push_back({imagePath, basenameOf(imagePath), sizeMB});
        self->refreshDiskList();
        self->syncUiState();
        self->log("Создан образ диска: " + imagePath);
    }

    static void cbOpenImage(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        const char* path = fl_input("Путь к образу:", "disk.fs");
        if (!path || std::string(path).empty()) return;
        const std::string imagePath = resolvePath(path);
        if (!self->vfs_.open(imagePath)) {
            fl_alert("Не удалось открыть образ.");
            self->log("Не удалось открыть образ");
            return;
        }
        self->images_.push_back({imagePath, basenameOf(imagePath), 10});
        self->refreshDiskList();
        self->syncUiState();
        self->log("Открыт образ диска: " + imagePath);
    }

    static void cbSettings(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        self->showGuideWindow();
    }

    static void cbNewMenu(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) return;
        int action = fl_choice("Выберите, что создать:", "Отмена", "Новая папка", "Новый файл");
        if (action == 0) return;
        std::string choice = (action == 1) ? "Новая папка" : "Новый файл";
        if (choice == "Новая папка") {
            const char* folder = fl_input("Имя новой папки:", "");
            if (!folder || std::string(folder).empty()) return;
            bool ok = self->vfs_.createDirectory(folder);
            self->log(ok ? ("Создана папка: " + std::string(folder)) : "Не удалось создать папку");
            if (ok) self->refreshFiles();
        } else if (choice == "Новый файл") {
            const char* file = fl_input("Имя нового файла:", "");
            if (!file || std::string(file).empty()) return;
            bool ok = self->vfs_.createFile(file);
            self->log(ok ? ("Создан файл: " + std::string(file)) : "Не удалось создать файл");
            if (ok) self->refreshFiles();
        }
    }

    static void cbImport(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) {
            fl_message("Сначала откройте или создайте образ диска.\n\nПодсказка: используйте кнопки \"+ Создать\" или \"Открыть\".");
            self->log("Импорт недоступен: образ диска не открыт");
            return;
        }
        const char* hostPathRaw = fl_input("Путь к файлу хоста:", "");
        if (!hostPathRaw || std::string(hostPathRaw).empty()) return;
        std::string hostPath = resolvePath(hostPathRaw);
        const char* target = fl_input("Сохранить как (необязательно):", "");
        std::string targetName = (target && std::string(target).size()) ? target : basenameOf(hostPath);

        std::ifstream in(hostPath, std::ios::binary);
        if (!in) {
            fl_alert("Не удалось открыть файл хоста.");
            self->log("Импорт не выполнен: файл хоста не найден");
            return;
        }

        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::string cwd = self->vfs_.getInfo().currentDirectory;
        if (targetName.empty()) targetName = "импорт.bin";
        std::string path = (targetName[0] == '/') ? targetName : ((cwd == "/") ? "/" + targetName : cwd + "/" + targetName);
        bool ok = self->vfs_.createFile(path) && self->vfs_.getRootDirectory().writeFile(path, bytes);
        self->log(ok ? ("Импортирован файл: " + targetName) : "Импорт не выполнен");
        if (ok) self->refreshFiles();
    }

    static void cbExport(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) {
            fl_message("Экспорт недоступен: образ диска не открыт.\n\nПодсказка: сначала откройте или создайте образ.");
            self->log("Экспорт недоступен: образ диска не открыт");
            return;
        }
        std::string name = self->selectedEntryName();
        if (name.empty() || self->selectedEntryIsDirectory()) {
            fl_message("Сначала выберите файл в таблице.\n\nПодсказка: экспорт работает только для файлов, не для папок.");
            self->log("Экспорт не выполнен: файл не выбран");
            return;
        }
        const char* hostPathRaw = fl_input("Путь назначения:", "");
        if (!hostPathRaw || std::string(hostPathRaw).empty()) return;
        std::string hostPath = resolvePath(hostPathRaw);
        std::string cwd = self->vfs_.getInfo().currentDirectory;
        std::string fullPath = (name[0] == '/') ? name : ((cwd == "/") ? "/" + name : cwd + "/" + name);
        std::vector<uint8_t> bytes;
        if (!self->vfs_.getRootDirectory().readFile(fullPath, bytes)) {
            self->log("Экспорт не выполнен");
            return;
        }
        std::ofstream out(hostPath, std::ios::binary | std::ios::trunc);
        bool ok = static_cast<bool>(out);
        if (ok && !bytes.empty()) out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        self->log(ok ? ("Экспортирован файл: " + name) : "Экспорт не выполнен");
    }

    static void cbDelete(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) {
            fl_message("Удаление недоступно: образ диска не открыт.\n\nПодсказка: сначала откройте или создайте образ.");
            self->log("Удаление недоступно: образ диска не открыт");
            return;
        }
        std::string name = self->selectedEntryName();
        if (name.empty()) {
            fl_message("Сначала выберите запись в таблице (файл или папку).");
            self->log("Удаление не выполнено: запись не выбрана");
            return;
        }
        std::string prompt = "Удалить \"" + name + "\"?";
        if (fl_choice("%s", "Отмена", "Удалить", nullptr, prompt.c_str()) != 1) return;
        std::string cwd = self->vfs_.getInfo().currentDirectory;
        std::string fullPath = (name[0] == '/') ? name : ((cwd == "/") ? "/" + name : cwd + "/" + name);
        bool ok = self->vfs_.remove(fullPath);
        self->log(ok ? ("Удалено: " + name) : "Удаление не выполнено");
        if (ok) self->refreshFiles();
    }

    static void cbRefresh(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        self->refreshFiles();
        self->log("Список файлов обновлён");
    }

    static void cbGoRoot(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) return;
        bool ok = self->vfs_.navigate("/");
        self->log(ok ? "Переход в директорию: /" : "Переход не выполнен");
        if (ok) self->refreshFiles();
    }

    static void cbGoUp(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) return;
        bool ok = self->vfs_.navigate("..");
        self->log(ok ? "Переход в родительскую директорию" : "Переход не выполнен");
        if (ok) self->refreshFiles();
    }

    static void cbToggleLog(Fl_Widget* w, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        self->logCollapsed_ = !self->logCollapsed_;
        w->label(self->logCollapsed_ ? "^ Журнал операций" : "v Журнал операций");
        if (self->logCollapsed_) {
            self->logList_->hide();
            self->logContainer_->resize(220, 658, 980, 42);
        } else {
            self->logList_->show();
            self->logContainer_->resize(220, 526, 980, 174);
        }
        self->window_->redraw();
    }

    static void cbClearLog(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        self->logList_->clear();
    }

    static void cbSelectDisk(Fl_Widget* w, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        int row = static_cast<Fl_Hold_Browser*>(w)->value();
        if (row <= 0 || row > static_cast<int>(self->images_.size())) return;
        const std::string& path = self->images_[static_cast<size_t>(row - 1)].path;
        if (self->vfs_.open(path)) {
            self->log("Переключен активный образ: " + self->images_[static_cast<size_t>(row - 1)].name);
            self->syncUiState();
        }
    }

    static void cbSelectFile(Fl_Widget* w, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        auto* list = static_cast<Fl_Hold_Browser*>(w);
        if (Fl::event_clicks() && list->value() > 0 && self->selectedEntryIsDirectory()) {
            std::string folder = self->selectedEntryName();
            bool ok = self->vfs_.navigate(folder);
            self->log(ok ? ("Открыта папка: " + folder) : "Не удалось открыть папку");
            if (ok) self->refreshFiles();
        }
    }
};

int main(int, char**) {
    FltkGuiApp app;
    return app.run();
}
