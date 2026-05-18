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
#include <FL/fl_draw.H>

#include "fsemulator/VirtualSystem.h"

#include <fstream>
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <CoreText/CoreText.h>
#endif

namespace {
constexpr const char* kUiFontFace = "Gill Sans";
constexpr const char* kUiFontFaceBold = "Gill Sans Bold";
Fl_Font kUiFont = FL_HELVETICA;
Fl_Font kUiFontBold = FL_HELVETICA_BOLD;

static bool fileExists(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return static_cast<bool>(in);
}

#if defined(__APPLE__)
static std::string bundleFontPath(const char* filename) {
    CFBundleRef bundle = CFBundleGetMainBundle();
    if (!bundle) return {};
    CFStringRef name = CFStringCreateWithCString(nullptr, filename, kCFStringEncodingUTF8);
    if (!name) return {};
    CFURLRef url = CFBundleCopyResourceURL(bundle, name, nullptr, CFSTR("fonts"));
    CFRelease(name);
    if (!url) return {};
    char path[4096];
    if (!CFURLGetFileSystemRepresentation(url, true, reinterpret_cast<UInt8*>(path), sizeof(path))) {
        CFRelease(url);
        return {};
    }
    CFRelease(url);
    return path;
}

static bool registerFontFile(const std::string& path) {
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(
        kCFAllocatorDefault,
        reinterpret_cast<const UInt8*>(path.c_str()),
        static_cast<CFIndex>(path.size()),
        false);
    if (!url) return false;
    CFErrorRef error = nullptr;
    const bool ok = CTFontManagerRegisterFontsForURL(url, kCTFontManagerScopeProcess, &error);
    if (error) CFRelease(error);
    CFRelease(url);
    return ok;
}
#endif

static void setupUiFonts() {
    const char* envPath = std::getenv("FSEMULATOR_FONT");
    const std::vector<std::string> candidates = {
        envPath ? envPath : "",
#if defined(__APPLE__)
        bundleFontPath("GillSans.ttc"),
        "/System/Library/Fonts/Supplemental/GillSans.ttc",
#endif
        "assets/fonts/GillSans.ttc",
        "../assets/fonts/GillSans.ttc",
        "../../assets/fonts/GillSans.ttc",
    };

    for (const std::string& path : candidates) {
        if (path.empty() || !fileExists(path)) continue;
#if defined(__APPLE__)
        registerFontFile(path);
#endif
        break;
    }

    Fl::set_font(FL_HELVETICA, kUiFontFace);
    Fl::set_font(FL_HELVETICA_BOLD, kUiFontFaceBold);
    Fl::set_font(FL_HELVETICA_ITALIC, kUiFontFace);
    Fl::set_font(FL_HELVETICA_BOLD_ITALIC, kUiFontFaceBold);
    kUiFont = FL_HELVETICA;
    kUiFontBold = FL_HELVETICA_BOLD;
}
}  // namespace

namespace Palette {
    static Fl_Color kBg          = fl_rgb_color(0x10, 0x12, 0x1A); // глубокий синий-чёрный
    static Fl_Color kSurface     = fl_rgb_color(0x18, 0x1B, 0x28); // карточный фон
    static Fl_Color kSidebar     = fl_rgb_color(0x13, 0x15, 0x20); // боковая панель
    static Fl_Color kBorder      = fl_rgb_color(0x28, 0x2C, 0x40); // границы
    static Fl_Color kAccent      = fl_rgb_color(0xD7, 0xFF, 0xFF); // мятно-ледяной акцент
    static Fl_Color kAccentDim   = fl_rgb_color(0x1A, 0x3A, 0x3A); // приглушённый акцент
    static Fl_Color kGreen       = fl_rgb_color(0x34, 0xD3, 0x99); // успех / файлы
    static Fl_Color kDanger      = fl_rgb_color(0xF8, 0x71, 0x71); // опасность
    static Fl_Color kDangerDim   = fl_rgb_color(0x4A, 0x1E, 0x1E); // приглушённый danger
    static Fl_Color kText        = fl_rgb_color(0xEA, 0xEC, 0xF4); // основной текст
    static Fl_Color kMuted       = fl_rgb_color(0x68, 0x6E, 0x90); // приглушённый текст
    static Fl_Color kSelect      = fl_rgb_color(0x1E, 0x35, 0x50); // выделение
    static Fl_Color kLogBg       = fl_rgb_color(0x0D, 0x0F, 0x18); // фон лога
}

namespace {
// ─── Утилиты ──────────────────────────────────────────────────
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
    time_t t = time(nullptr); tm local{};
#if defined(_WIN32)
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    std::ostringstream o;
    o << std::setfill('0') << std::setw(2) << local.tm_hour << ":"
      << std::setfill('0') << std::setw(2) << local.tm_min << ":"
      << std::setfill('0') << std::setw(2) << local.tm_sec;
    return o.str();
}
static std::string todayDate() {
    time_t t = time(nullptr); tm local{};
#if defined(_WIN32)
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    std::ostringstream o;
    o << (local.tm_year + 1900) << "-"
      << std::setfill('0') << std::setw(2) << (local.tm_mon + 1) << "-"
      << std::setfill('0') << std::setw(2) << local.tm_mday;
    return o.str();
}
static std::string formatSizeBytes(size_t bytes) {
    if (bytes < 1024) return std::to_string(bytes) + " B";
    if (bytes < 1024*1024) {
        std::ostringstream o; o << std::fixed << std::setprecision(1) << bytes/1024.0 << " KB";
        return o.str();
    }
    std::ostringstream o; o << std::fixed << std::setprecision(1) << bytes/(1024.0*1024.0) << " MB";
    return o.str();
}

struct DiskImageItem { std::string path, name; int sizeMB = 0; };
} // namespace

// ─────────────────────────────────────────────────────────────
//  Кастомная кнопка — плоская, прямоугольная
// ─────────────────────────────────────────────────────────────
class RoundButton : public Fl_Button {
public:
    enum Style { FILLED, OUTLINED, GHOST, DANGER };

    Style style_ = FILLED;

    RoundButton(int x, int y, int w, int h, const char* lbl = nullptr,
                Style s = FILLED)
        : Fl_Button(x, y, w, h, lbl), style_(s)
    {
        box(FL_FLAT_BOX);
        down_box(FL_FLAT_BOX);
        switch (s) {
        case FILLED:
            color(Palette::kAccent);
            labelcolor(fl_rgb_color(0x05, 0x08, 0x12));
            break;
        case OUTLINED:
            color(Palette::kSurface);
            labelcolor(Palette::kText);
            break;
        case GHOST:
            color(Palette::kSurface);
            labelcolor(Palette::kMuted);
            break;
        case DANGER:
            color(Palette::kDangerDim);
            labelcolor(Palette::kDanger);
            break;
        }
        labelfont(kUiFontBold);
        labelsize(13);
    }

    void draw() override {
        bool hover  = (Fl::belowmouse() == this);
        bool pushed = (Fl::pushed()      == this);

        Fl_Color bg = color();
        if (hover  && style_ == FILLED)   bg = fl_lighter(bg);
        if (pushed && style_ == FILLED)   bg = fl_darker(bg);
        if (hover  && style_ == OUTLINED) bg = Palette::kAccentDim;
        if (hover  && style_ == DANGER)   bg = fl_rgb_color(0x5A, 0x22, 0x22);

        // фон — прямоугольник
        fl_color(bg);
        fl_rectf(x(), y(), w(), h());

        // обводка для OUTLINED / GHOST
        if (style_ == OUTLINED || style_ == GHOST) {
            Fl_Color borderClr = (style_ == OUTLINED && hover)
                ? Palette::kAccent : Palette::kBorder;
            fl_color(borderClr);
            fl_rect(x(), y(), w(), h());
        }

        // нижнее подчёркивание при hover для OUTLINED
        if (style_ == OUTLINED && hover) {
            fl_color(Palette::kAccent);
            fl_line_style(FL_SOLID, 2);
            fl_line(x()+2, y()+h()-2, x()+w()-2, y()+h()-2);
            fl_line_style(0);
        }

        draw_label();
        if (Fl::focus() == this) draw_focus();
    }
};

// ─────────────────────────────────────────────────────────────
//  Разделитель-линия
// ─────────────────────────────────────────────────────────────
class Divider : public Fl_Box {
public:
    Divider(int x, int y, int w) : Fl_Box(x, y, w, 1) {
        box(FL_FLAT_BOX);
        color(Palette::kBorder);
    }
    void draw() override {
        fl_color(Palette::kBorder);
        fl_line(x(), y(), x()+w(), y());
    }
};

// ─────────────────────────────────────────────────────────────
//  Бейдж-тег для статуса
// ─────────────────────────────────────────────────────────────
class Badge : public Fl_Box {
public:
    Badge(int x, int y, int w, int h, const char* lbl)
        : Fl_Box(x, y, w, h, lbl)
    {
        box(FL_FLAT_BOX);
        color(Palette::kAccentDim);
        labelcolor(Palette::kAccent);
        labelfont(kUiFontBold);
        labelsize(11);
    }
    void draw() override {
        fl_color(color());
        fl_rectf(x(), y(), w(), h());
        draw_label();
    }
};

// ─────────────────────────────────────────────────────────────
//  Главный класс приложения
// ─────────────────────────────────────────────────────────────
class FltkGuiApp {
public:
    FltkGuiApp() { buildUi(); }
    int run() {
        window_->show();
        log("Интерфейс готов — добро пожаловать в FS-Emulator.");
        return Fl::run();
    }

private:
    Fl_Window*      window_        = nullptr;
    Fl_Hold_Browser* diskList_     = nullptr;
    Fl_Hold_Browser* fileList_     = nullptr;
    Fl_Hold_Browser* logList_      = nullptr;
    Fl_Group*        logContainer_ = nullptr;
    Fl_Box*          emptyState_   = nullptr;
    Fl_Input*        breadcrumbInput_ = nullptr;
    Fl_Window*       guideWindow_  = nullptr;
    Fl_Text_Buffer*  guideBuffer_  = nullptr;
    Badge*           statusBadge_  = nullptr;

    std::vector<DiskImageItem> images_;
    std::vector<std::string>   entries_;
    VirtualSystem vfs_;
    bool logCollapsed_ = false;

    // ── стиль браузеров ───────────────────────────────────────
    static void styleBrowser(Fl_Hold_Browser* b, Fl_Color bg, int tsize = 13) {
        b->textsize(tsize);
        b->box(FL_FLAT_BOX);
        b->color(bg);
        b->textcolor(Palette::kText);
        b->selection_color(Palette::kSelect);
    }

    // ── направляющее окно ─────────────────────────────────────
    void showGuideWindow() {
        if (!guideWindow_) {
            guideWindow_ = new Fl_Window(920, 700, "Руководство — FS-Emulator");
            guideWindow_->color(Palette::kBg);

            auto* hdr = new Fl_Box(0, 0, 920, 48, "  Руководство пользователя");
            hdr->box(FL_FLAT_BOX);
            hdr->color(Palette::kSurface);
            hdr->labelcolor(Palette::kAccent);
            hdr->labelfont(kUiFontBold);
            hdr->labelsize(18);
            hdr->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

            auto* text = new Fl_Text_Display(16, 56, 888, 590);
            text->box(FL_BORDER_BOX);
            text->color(Palette::kSurface);
            text->textcolor(Palette::kText);
            text->textfont(kUiFont);
            text->textsize(14);
            guideBuffer_ = new Fl_Text_Buffer();
            text->buffer(guideBuffer_);

            auto* closeBtn = new RoundButton(780, 658, 124, 32, "Закрыть",
                                             RoundButton::OUTLINED);
            closeBtn->callback([](Fl_Widget*, void* d){
                static_cast<Fl_Window*>(d)->hide();
            }, guideWindow_);

            guideWindow_->end();
        }
        const std::string guide = R"(FS-Emulator GUI — подробное руководство

1. Назначение интерфейса
Управление виртуальной файловой системой внутри файла-образа.
Создавайте/открывайте образы, работайте с файлами, импортируйте/экспортируйте данные.

2. Левая панель: Образы диска
  + Создать  — новый файл-образ (имя + размер МБ)
  Открыть    — существующий образ по пути
  Список     — переключение активного образа
  Настройки  — это руководство

3. Верхняя панель действий
  + Новый   → Новая папка / Новый файл
  Импорт    — скопировать файл хоста в ВФС
  Экспорт   — сохранить файл ВФС на хост
  Удалить   — удалить выбранную запись
  ⟳         — обновить список файлов

4. Навигация
  Корень — перейти в «/»
  Вверх  — родительская директория
  Двойной клик по папке — войти в неё

5. Журнал операций
  v / ^    — свернуть/развернуть
  x        — очистить журнал
  Формат: [чч:мм:сс] сообщение

6. Типичные ошибки
  «Сначала выберите файл.»  — экспорт без выделения
  «Сначала выберите запись.»— удаление без выделения
  «Не удалось открыть файл хоста.» — неверный путь импорта
)";
        guideBuffer_->text(guide.c_str());
        guideWindow_->show();
        guideWindow_->take_focus();
    }

    // ── построение UI ─────────────────────────────────────────
    void buildUi() {
        Fl::scheme("gtk+");
        setupUiFonts();

        window_ = new Fl_Window(1240, 720, "FS-Emulator  ·  Файловый менеджер");
        window_->color(Palette::kBg);

        // ┌── Sidebar 228px ───────────────────────────────────┐
        Fl_Group* sidebar = new Fl_Group(0, 0, 228, 720);
        sidebar->box(FL_FLAT_BOX);
        sidebar->color(Palette::kSidebar);

        // логотип / заголовок
        auto* logo = new Fl_Box(16, 18, 196, 32, "  FS-Emulator");
        logo->box(FL_FLAT_BOX);
        logo->color(Palette::kSidebar);
        logo->labelcolor(fl_rgb_color(0xD7, 0xFF, 0xE4));
        logo->labelfont(kUiFontBold);
        logo->labelsize(16);
        logo->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

        new Divider(0, 58, 228);

        // кнопки создать / открыть
        auto* createDisk = new RoundButton(14, 68, 96, 32, "+ Создать",
                                           RoundButton::FILLED);
        auto* openDisk   = new RoundButton(118, 68, 96, 32, "Открыть",
                                           RoundButton::OUTLINED);

        // метка секции
        auto* diskLabel = new Fl_Box(16, 112, 196, 16, "ОБРАЗЫ ДИСКА");
        diskLabel->labelcolor(Palette::kMuted);
        diskLabel->labelfont(kUiFontBold);
        diskLabel->labelsize(10);
        diskLabel->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

        diskList_ = new Fl_Hold_Browser(10, 132, 208, 520);
        styleBrowser(diskList_, Palette::kSidebar, 13);
        diskList_->textfont(kUiFont);

        new Divider(0, 660, 228);

        auto* settings = new RoundButton(14, 668, 200, 32, "Настройки",
                                         RoundButton::GHOST);
        sidebar->end();

        // ┌── Основная область ───────────────────────────────┐
        Fl_Group* mainArea = new Fl_Group(228, 0, 1012, 720);

        // Toolbar 52px
        Fl_Group* toolbar = new Fl_Group(228, 0, 1012, 52);
        toolbar->box(FL_FLAT_BOX);
        toolbar->color(Palette::kSurface);

        auto* newBtn    = new RoundButton(248, 10, 136, 32, "+ Новый",    RoundButton::OUTLINED);
        auto* importBtn = new RoundButton(396, 10, 136, 32, "↑ Импорт",  RoundButton::OUTLINED);
        auto* exportBtn = new RoundButton(544, 10, 136, 32, "↓ Экспорт", RoundButton::OUTLINED);
        auto* deleteBtn = new RoundButton(692, 10, 136, 32, "✕ Удалить", RoundButton::OUTLINED);

        // статус-бейдж
        statusBadge_ = new Badge(848, 16, 88, 20, "НЕТ ОБРАЗА");

        auto* refreshBtn = new RoundButton(1192, 10, 36, 32, "⟳", RoundButton::GHOST);
        refreshBtn->labelsize(16);
        toolbar->end();

        new Divider(228, 52, 1012);

        // Breadcrumb 38px
        Fl_Group* breadcrumb = new Fl_Group(228, 53, 1012, 38);
        breadcrumb->box(FL_FLAT_BOX);
        breadcrumb->color(Palette::kBg);

        auto* rootBtn = new RoundButton(240, 60, 72, 24, "/ Корень", RoundButton::GHOST);
        rootBtn->labelsize(12);

        breadcrumbInput_ = new Fl_Input(322, 60, 820, 24);
        breadcrumbInput_->readonly(1);
        breadcrumbInput_->box(FL_BORDER_BOX);
        breadcrumbInput_->color(Palette::kSurface);
        breadcrumbInput_->textcolor(Palette::kMuted);
        breadcrumbInput_->textsize(13);
        breadcrumbInput_->textfont(kUiFont);

        auto* upBtn = new RoundButton(1152, 60, 76, 24, "↑ Вверх", RoundButton::GHOST);
        upBtn->labelsize(12);
        breadcrumb->end();

        new Divider(228, 91, 1012);

        // Заголовок таблицы (нарисованный)
        auto* tableHeader = new Fl_Box(240, 96, 980, 24);
        tableHeader->box(FL_FLAT_BOX);
        tableHeader->color(Palette::kBg);
        tableHeader->label("Имя\t\t\t\t\t\t\t\tРазмер\t\tДата");
        tableHeader->labelcolor(Palette::kMuted);
        tableHeader->labelfont(kUiFontBold);
        tableHeader->labelsize(11);
        tableHeader->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

        // Список файлов
        fileList_ = new Fl_Hold_Browser(240, 120, 980, 420);
        styleBrowser(fileList_, Palette::kBg, 14);
        fileList_->textfont(kUiFont);
        fileList_->column_char('\t');
        static int fileColumns[] = {560, 150, 240, 0};
        fileList_->column_widths(fileColumns);

        // Пустое состояние
        emptyState_ = new Fl_Box(240, 120, 980, 420,
            "Образ диска не открыт\n\nСоздайте новый или откройте существующий образ");
        emptyState_->labelfont(kUiFont);
        emptyState_->labelsize(18);
        emptyState_->labelcolor(Palette::kMuted);
        emptyState_->hide();

        // ── Журнал 174px ────────────────────────────────────
        logContainer_ = new Fl_Group(228, 546, 1012, 174);
        logContainer_->box(FL_FLAT_BOX);
        logContainer_->color(Palette::kSurface);

        new Divider(228, 546, 1012);

        auto* logHeader = new Fl_Box(240, 550, 200, 22, "ЖУРНАЛ ОПЕРАЦИЙ");
        logHeader->labelcolor(Palette::kMuted);
        logHeader->labelfont(kUiFontBold);
        logHeader->labelsize(10);
        logHeader->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

        auto* toggleLog = new RoundButton(240, 548, 180, 24, "v Журнал операций",
                                          RoundButton::GHOST);
        toggleLog->labelsize(11);
        auto* clearLog  = new RoundButton(1188, 548, 40, 24, "✕", RoundButton::GHOST);
        clearLog->labelsize(11);

        logList_ = new Fl_Hold_Browser(240, 578, 980, 132);
        logList_->textfont(kUiFont);
        logList_->textsize(12);
        logList_->box(FL_FLAT_BOX);
        logList_->color(Palette::kLogBg);
        logList_->textcolor(Palette::kGreen);
        logList_->selection_color(Palette::kSelect);

        logContainer_->end();
        mainArea->end();

        // ── Callbacks ────────────────────────────────────────
        createDisk->callback(cbCreateImage, this);
        openDisk->callback(cbOpenImage,     this);
        settings->callback(cbSettings,      this);
        newBtn->callback(cbNewMenu,          this);
        importBtn->callback(cbImport,        this);
        exportBtn->callback(cbExport,        this);
        deleteBtn->callback(cbDelete,        this);
        refreshBtn->callback(cbRefresh,      this);
        rootBtn->callback(cbGoRoot,          this);
        upBtn->callback(cbGoUp,              this);
        toggleLog->callback(cbToggleLog,     this);
        clearLog->callback(cbClearLog,       this);
        diskList_->callback(cbSelectDisk,    this);
        fileList_->callback(cbSelectFile,    this);
        fileList_->when(FL_WHEN_RELEASE | FL_WHEN_ENTER_KEY_ALWAYS);

        window_->resizable(mainArea);
        window_->end();
        syncUiState();
    }

    // ── состояние ─────────────────────────────────────────────
    bool hasMountedImage() const { return vfs_.getInfo().isMounted; }

    void updateStatusBadge() {
        if (!statusBadge_) return;
        if (hasMountedImage()) {
            statusBadge_->label("АКТИВЕН");
            statusBadge_->color(fl_rgb_color(0x10, 0x3A, 0x28));
            statusBadge_->labelcolor(Palette::kGreen);
        } else {
            statusBadge_->label("НЕТ ОБРАЗА");
            statusBadge_->color(Palette::kDangerDim);
            statusBadge_->labelcolor(Palette::kDanger);
        }
        statusBadge_->redraw();
    }

    void syncUiState() {
        updateStatusBadge();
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
        entries_ = vfs_.list(vfs_.getInfo().currentDirectory);
        const std::string cwd  = vfs_.getInfo().currentDirectory;
        const std::string date = todayDate();
        for (const std::string& e : entries_) {
            bool        dir  = !e.empty() && e.back() == '/';
            std::string name = e;
            if (!name.empty() && name.back() == '/') name.pop_back();
            std::string fullPath = (name.empty() || name[0] == '/')
                ? name : ((cwd == "/") ? "/" + name : cwd + "/" + name);
            Inode inode = vfs_.getRootDirectory().findGet(fullPath);
            std::string size = dir ? "—" : formatSizeBytes(static_cast<size_t>(inode.sizeBytes));
            // иконка: 📁 для папки, 📄 для файла (символ FL)
            std::string icon = dir ? "@#-1+1f4c1 " : "@#-1+1f4c4 ";
            std::string row  = icon + name + "\t" + size + "\t" + date;
            fileList_->add(row.c_str());
        }
        breadcrumbInput_->value(cwd.c_str());
        log("Директория: " + cwd);
    }

    void refreshDiskList() {
        diskList_->clear();
        for (size_t i = 0; i < images_.size(); ++i) {
            std::ostringstream line;
            line << "  " << images_[i].name << "  ·  " << images_[i].sizeMB << " MB";
            diskList_->add(line.str().c_str());
        }
    }

    void log(const std::string& msg) {
        logList_->add(("  [" + nowTime() + "]  " + msg).c_str());
    }

    std::string selectedEntryName() const {
        int row = fileList_->value();
        if (row <= 0 || row > static_cast<int>(entries_.size())) return {};
        std::string name = entries_[static_cast<size_t>(row - 1)];
        if (!name.empty() && name.back() == '/') name.pop_back();
        return name;
    }

    bool selectedEntryIsDirectory() const {
        int row = fileList_->value();
        if (row <= 0 || row > static_cast<int>(entries_.size())) return false;
        return !entries_[static_cast<size_t>(row - 1)].empty()
            && entries_[static_cast<size_t>(row - 1)].back() == '/';
    }

    // ── Callbacks ─────────────────────────────────────────────
    static void cbCreateImage(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        const char* name = fl_input("Имя образа:", "disk.fs");
        if (!name || std::string(name).empty()) return;
        const char* sizeRaw = fl_input("Размер (МБ):", "10");
        int sizeMB = sizeRaw ? std::max(1, atoi(sizeRaw)) : 10;
        std::string imagePath = resolvePath(name);
        if (!self->vfs_.createNewWithSize(imagePath, static_cast<size_t>(sizeMB)*1024*1024, 4096)) {
            fl_alert("Не удалось создать образ.");
            self->log("Ошибка: не удалось создать образ");
            return;
        }
        self->images_.push_back({imagePath, basenameOf(imagePath), sizeMB});
        self->refreshDiskList();
        self->syncUiState();
        self->log("Создан образ: " + imagePath);
    }

    static void cbOpenImage(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        const char* path = fl_input("Путь к образу:", "disk.fs");
        if (!path || std::string(path).empty()) return;
        std::string imagePath = resolvePath(path);
        if (!self->vfs_.open(imagePath)) {
            fl_alert("Не удалось открыть образ.");
            self->log("Ошибка: не удалось открыть образ");
            return;
        }
        self->images_.push_back({imagePath, basenameOf(imagePath), 10});
        self->refreshDiskList();
        self->syncUiState();
        self->log("Открыт образ: " + imagePath);
    }

    static void cbSettings(Fl_Widget*, void* data) {
        static_cast<FltkGuiApp*>(data)->showGuideWindow();
    }

    static void cbNewMenu(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) return;
        int action = fl_choice("Создать:", "Отмена", "Папку", "Файл");
        if (action == 0) return;
        if (action == 1) {
            const char* folder = fl_input("Имя новой папки:", "");
            if (!folder || std::string(folder).empty()) return;
            bool ok = self->vfs_.createDirectory(folder);
            self->log(ok ? "Создана папка: " + std::string(folder) : "Ошибка: папка не создана");
            if (ok) self->refreshFiles();
        } else {
            const char* file = fl_input("Имя нового файла:", "");
            if (!file || std::string(file).empty()) return;
            bool ok = self->vfs_.createFile(file);
            self->log(ok ? "Создан файл: " + std::string(file) : "Ошибка: файл не создан");
            if (ok) self->refreshFiles();
        }
    }

    static void cbImport(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) {
            fl_message("Сначала откройте или создайте образ диска.");
            self->log("Импорт недоступен: нет образа");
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
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        std::string cwd = self->vfs_.getInfo().currentDirectory;
        if (targetName.empty()) targetName = "import.bin";
        std::string path = (targetName[0] == '/') ? targetName
            : ((cwd == "/") ? "/" + targetName : cwd + "/" + targetName);
        bool ok = self->vfs_.createFile(path) && self->vfs_.getRootDirectory().writeFile(path, bytes);
        self->log(ok ? "Импортирован файл: " + targetName : "Ошибка импорта");
        if (ok) self->refreshFiles();
    }

    static void cbExport(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) {
            fl_message("Экспорт недоступен: нет образа.");
            self->log("Экспорт недоступен: нет образа");
            return;
        }
        std::string name = self->selectedEntryName();
        if (name.empty() || self->selectedEntryIsDirectory()) {
            fl_message("Выберите файл в таблице.");
            self->log("Экспорт: файл не выбран");
            return;
        }
        const char* hostPathRaw = fl_input("Путь назначения:", "");
        if (!hostPathRaw || std::string(hostPathRaw).empty()) return;
        std::string hostPath = resolvePath(hostPathRaw);
        std::string cwd = self->vfs_.getInfo().currentDirectory;
        std::string fullPath = (name[0] == '/') ? name
            : ((cwd == "/") ? "/" + name : cwd + "/" + name);
        std::vector<uint8_t> bytes;
        if (!self->vfs_.getRootDirectory().readFile(fullPath, bytes)) {
            self->log("Экспорт не выполнен");
            return;
        }
        std::ofstream out(hostPath, std::ios::binary | std::ios::trunc);
        bool ok = static_cast<bool>(out);
        if (ok && !bytes.empty())
            out.write(reinterpret_cast<const char*>(bytes.data()),
                      static_cast<std::streamsize>(bytes.size()));
        self->log(ok ? "Экспортирован файл: " + name : "Ошибка экспорта");
    }

    static void cbDelete(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) {
            fl_message("Удаление недоступно: нет образа.");
            self->log("Удаление: нет образа");
            return;
        }
        std::string name = self->selectedEntryName();
        if (name.empty()) {
            fl_message("Выберите запись в таблице.");
            self->log("Удаление: запись не выбрана");
            return;
        }
        std::string prompt = "Удалить «" + name + "»?";
        if (fl_choice("%s", "Отмена", "Удалить", nullptr, prompt.c_str()) != 1) return;
        std::string cwd = self->vfs_.getInfo().currentDirectory;
        std::string fullPath = (name[0] == '/') ? name
            : ((cwd == "/") ? "/" + name : cwd + "/" + name);
        bool ok = self->vfs_.remove(fullPath);
        self->log(ok ? "Удалено: " + name : "Ошибка удаления");
        if (ok) self->refreshFiles();
    }

    static void cbRefresh(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        self->refreshFiles();
        self->log("Список обновлён");
    }

    static void cbGoRoot(Fl_Widget*, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        if (!self->hasMountedImage()) return;
        bool ok = self->vfs_.navigate("/");
        self->log(ok ? "Переход в /": "Переход не выполнен");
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
            self->logContainer_->resize(228, 684, 1012, 36);
        } else {
            self->logList_->show();
            self->logContainer_->resize(228, 546, 1012, 174);
        }
        self->window_->redraw();
    }

    static void cbClearLog(Fl_Widget*, void* data) {
        static_cast<FltkGuiApp*>(data)->logList_->clear();
    }

    static void cbSelectDisk(Fl_Widget* w, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        int row = static_cast<Fl_Hold_Browser*>(w)->value();
        if (row <= 0 || row > static_cast<int>(self->images_.size())) return;
        const std::string& path = self->images_[static_cast<size_t>(row-1)].path;
        if (self->vfs_.open(path)) {
            self->log("Активный образ: " + self->images_[static_cast<size_t>(row-1)].name);
            self->syncUiState();
        }
    }

    static void cbSelectFile(Fl_Widget* w, void* data) {
        auto* self = static_cast<FltkGuiApp*>(data);
        auto* list = static_cast<Fl_Hold_Browser*>(w);
        if (Fl::event_clicks() && list->value() > 0 && self->selectedEntryIsDirectory()) {
            std::string folder = self->selectedEntryName();
            bool ok = self->vfs_.navigate(folder);
            self->log(ok ? "Открыта папка: " + folder : "Не удалось открыть папку");
            if (ok) self->refreshFiles();
        }
    }
};

int main(int, char**) {
    FltkGuiApp app;
    return app.run();
}