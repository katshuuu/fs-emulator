#import <Cocoa/Cocoa.h>

#include "fsemulator/VirtualSystem.h"
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

static NSString* ToNSString(const std::string& value) {
    return [NSString stringWithUTF8String:value.c_str()];
}

static NSString* ResolvePath(NSString* rawPath) {
    NSString* expanded = [rawPath stringByExpandingTildeInPath];
    if ([expanded length] == 0) return expanded;
    if ([expanded isAbsolutePath]) return expanded;
    return [[NSHomeDirectory() stringByAppendingPathComponent:expanded] stringByStandardizingPath];
}

@interface AppDelegate : NSObject <NSApplicationDelegate, NSTableViewDataSource, NSTableViewDelegate>
@end

@implementation AppDelegate {
    NSWindow* _window;
    NSTextField* _imageField;
    NSTextField* _sizeField;
    NSTextField* _hostPathField;
    NSTextField* _nameField;
    NSTextField* _pathField;
    NSTableView* _tableView;
    NSTextView* _logView;
    std::vector<std::string> _entries;
    VirtualSystem _vfs;
}

- (void)appendLog:(const std::string&)message {
    NSString* line = [NSString stringWithFormat:@"%@\n", ToNSString(message)];
    NSAttributedString* attributed = [[NSAttributedString alloc] initWithString:line];
    [[_logView textStorage] appendAttributedString:attributed];
    [_logView scrollRangeToVisible:NSMakeRange([[_logView string] length], 0)];
}

- (std::string)imagePath {
    NSString* value = [_imageField stringValue];
    if ([value length] == 0) {
        value = @"disk.fs";
    }
    NSString* resolved = ResolvePath(value);
    return std::string([resolved UTF8String]);
}

- (size_t)imageSizeMB {
    NSInteger value = [_sizeField integerValue];
    if (value <= 0) {
        return 10;
    }
    return static_cast<size_t>(value);
}

- (std::string)entryName {
    NSString* value = [_nameField stringValue];
    return std::string([value UTF8String]);
}

- (std::string)hostPath {
    NSString* value = [_hostPathField stringValue];
    NSString* resolved = ResolvePath(value);
    return std::string([resolved UTF8String]);
}

- (std::string)targetPath {
    NSString* value = [_pathField stringValue];
    return std::string([value UTF8String]);
}

- (std::string)selectedEntryName {
    NSInteger row = [_tableView selectedRow];
    if (row < 0 || row >= static_cast<NSInteger>(_entries.size())) return {};
    std::string entry = _entries[static_cast<size_t>(row)];
    if (!entry.empty() && entry.back() == '/') entry.pop_back();
    return entry;
}

- (bool)selectedEntryIsDirectory {
    NSInteger row = [_tableView selectedRow];
    if (row < 0 || row >= static_cast<NSInteger>(_entries.size())) return false;
    const std::string& entry = _entries[static_cast<size_t>(row)];
    return !entry.empty() && entry.back() == '/';
}

- (void)syncSelectionToEntryField {
    std::string selected = [self selectedEntryName];
    if (!selected.empty()) {
        [_nameField setStringValue:ToNSString(selected)];
    }
}

- (void)refreshList {
    SystemInfo info = _vfs.getInfo();
    _entries = _vfs.list(info.currentDirectory);
    [_tableView reloadData];

    [self appendLog:("Текущая директория: " + info.currentDirectory)];
    if (_entries.empty()) [self appendLog:"Список пуст"];
}

- (void)createImage:(id)sender {
    (void)sender;
    std::string path = [self imagePath];
    size_t sizeMB = [self imageSizeMB];
    bool ok = _vfs.createNewWithSize(path, sizeMB * 1024 * 1024, 4096);
    [self appendLog:(ok ? "Создан новый образ: " + path : "Не удалось создать образ")];
    if (ok) [self refreshList];
}

- (void)openImage:(id)sender {
    (void)sender;
    std::string path = [self imagePath];
    bool ok = _vfs.open(path);
    [self appendLog:(ok ? "Открыт образ: " + path : "Не удалось открыть образ")];
    if (ok) [self refreshList];
}

- (void)closeImage:(id)sender {
    (void)sender;
    bool ok = _vfs.close();
    [self appendLog:(ok ? "Образ закрыт" : "Не удалось закрыть образ")];
}

- (void)createDirectory:(id)sender {
    (void)sender;
    std::string name = [self entryName];
    if (name.empty()) {
        [self appendLog:"Введите имя папки в поле \"Имя записи\""];
        return;
    }
    bool ok = _vfs.createDirectory(name);
    [self appendLog:(ok ? "Папка создана: " + name : "Не удалось создать папку")];
    if (ok) [self refreshList];
}

- (void)createFile:(id)sender {
    (void)sender;
    std::string name = [self entryName];
    if (name.empty()) {
        [self appendLog:"Введите имя файла в поле \"Имя записи\""];
        return;
    }
    bool ok = _vfs.createFile(name);
    [self appendLog:(ok ? "Файл создан: " + name : "Не удалось создать файл")];
    if (ok) [self refreshList];
}

- (void)importFile:(id)sender {
    (void)sender;
    std::string hostPath = [self hostPath];
    std::string targetName = [self entryName];
    if (hostPath.empty()) {
        [self appendLog:"Введите путь к файлу хоста"];
        return;
    }

    std::ifstream in(hostPath, std::ios::binary);
    if (!in) {
        [self appendLog:"Не удалось открыть файл хоста"];
        return;
    }

    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (targetName.empty()) {
        size_t slash = hostPath.find_last_of("/\\");
        targetName = (slash == std::string::npos) ? hostPath : hostPath.substr(slash + 1);
    }

    std::string cwd = _vfs.getInfo().currentDirectory;
    std::string targetPath = targetName;
    if (!targetPath.empty() && targetPath[0] != '/') {
        targetPath = (cwd == "/") ? ("/" + targetPath) : (cwd + "/" + targetPath);
    }

    bool ok = _vfs.createFile(targetPath) && _vfs.getRootDirectory().writeFile(targetPath, data);
    [self appendLog:(ok ? "Файл импортирован" : "Импорт не выполнен")];
    if (ok) [self refreshList];
}

- (void)exportFile:(id)sender {
    (void)sender;
    std::string name = [self entryName];
    if (name.empty()) name = [self selectedEntryName];
    std::string hostPath = [self hostPath];
    if (name.empty() || hostPath.empty()) {
        [self appendLog:"Для экспорта выберите файл в списке (или введите имя) и путь хоста"];
        return;
    }
    std::string cwd = _vfs.getInfo().currentDirectory;
    std::string fullPath = (name.size() > 0 && name[0] == '/') ? name : ((cwd == "/") ? ("/" + name) : (cwd + "/" + name));
    Inode inode = _vfs.getRootDirectory().findGet(fullPath);
    if (inode.inodeNumber < 0 || inode.fileType == "directory") {
        [self appendLog:"Экспорт возможен только для файла"];
        return;
    }

    std::vector<uint8_t> data;
    if (!_vfs.getRootDirectory().readFile(fullPath, data)) {
        [self appendLog:"Экспорт не выполнен"];
        return;
    }
    std::ofstream out(hostPath, std::ios::binary | std::ios::trunc);
    bool ok = static_cast<bool>(out);
    if (ok && !data.empty()) {
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        ok = static_cast<bool>(out);
    }
    [self appendLog:(ok ? "Файл экспортирован" : "Экспорт не выполнен")];
}

- (void)deleteFileAction:(id)sender {
    (void)sender;
    std::string name = [self entryName];
    if (name.empty()) name = [self selectedEntryName];
    if (name.empty()) {
        [self appendLog:"Выберите файл в списке или введите имя файла"];
        return;
    }
    std::string cwd = _vfs.getInfo().currentDirectory;
    std::string fullPath = (name.size() > 0 && name[0] == '/') ? name : ((cwd == "/") ? ("/" + name) : (cwd + "/" + name));
    Inode inode = _vfs.getRootDirectory().findGet(fullPath);
    if (inode.inodeNumber < 0 || inode.fileType == "directory") {
        [self appendLog:"Выбран не файл. Для папки используйте \"Удалить папку\""];
        return;
    }
    bool ok = _vfs.remove(fullPath);
    [self appendLog:(ok ? "Файл удалён: " + name : "Удалить файл не удалось")];
    if (ok) [self refreshList];
}

- (void)deleteDirectoryAction:(id)sender {
    (void)sender;
    std::string name = [self entryName];
    if (name.empty()) name = [self selectedEntryName];
    if (name.empty()) {
        [self appendLog:"Выберите директорию в списке или введите имя"];
        return;
    }
    std::string cwd = _vfs.getInfo().currentDirectory;
    std::string fullPath = (name.size() > 0 && name[0] == '/') ? name : ((cwd == "/") ? ("/" + name) : (cwd + "/" + name));
    Inode inode = _vfs.getRootDirectory().findGet(fullPath);
    if (inode.inodeNumber < 0 || inode.fileType != "directory") {
        [self appendLog:"Выбран не каталог. Для файла используйте \"Удалить файл\""];
        return;
    }
    bool ok = _vfs.remove(fullPath);
    [self appendLog:(ok ? "Директория удалена: " + name : "Удалить директорию не удалось")];
    if (ok) [self refreshList];
}

- (void)changeDirectoryAction:(id)sender {
    (void)sender;
    std::string path = [self targetPath];
    if (path.empty()) path = [self selectedEntryName];
    if (path.empty()) {
        [self appendLog:"Введите путь или выберите папку в списке"];
        return;
    }
    if (path == [self selectedEntryName] && ![self selectedEntryIsDirectory]) {
        [self appendLog:"Нельзя перейти в файл. Выберите папку."];
        return;
    }
    bool ok = _vfs.navigate(path);
    [self appendLog:(ok ? "Переход выполнен: " + _vfs.getInfo().currentDirectory : "Переход не выполнен")];
    if (ok) [self refreshList];
}

- (void)goUpDirectory:(id)sender {
    (void)sender;
    bool ok = _vfs.navigate("..");
    [self appendLog:(ok ? "Переход вверх выполнен" : "Переход вверх не выполнен")];
    if (ok) [self refreshList];
}

- (void)goRootDirectory:(id)sender {
    (void)sender;
    bool ok = _vfs.navigate("/");
    [self appendLog:(ok ? "Переход в корень выполнен" : "Переход в корень не выполнен")];
    if (ok) [self refreshList];
}

- (void)listEntries:(id)sender {
    (void)sender;
    [self refreshList];
}

- (NSInteger)numberOfRowsInTableView:(NSTableView*)tableView {
    (void)tableView;
    return static_cast<NSInteger>(_entries.size());
}

- (NSView*)tableView:(NSTableView*)tableView
   viewForTableColumn:(NSTableColumn*)tableColumn
                  row:(NSInteger)row {
    (void)tableColumn;
    NSTextField* cell = [tableView makeViewWithIdentifier:@"EntryCell" owner:self];
    if (!cell) {
        cell = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 320, 24)];
        [cell setIdentifier:@"EntryCell"];
        [cell setBezeled:NO];
        [cell setDrawsBackground:NO];
        [cell setEditable:NO];
        [cell setSelectable:NO];
    }

    if (row >= 0 && row < static_cast<NSInteger>(_entries.size())) {
        [cell setStringValue:ToNSString(_entries[static_cast<size_t>(row)])];
    } else {
        [cell setStringValue:@""];
    }
    return cell;
}

- (void)tableViewSelectionDidChange:(NSNotification*)notification {
    (void)notification;
    [self syncSelectionToEntryField];
}

- (void)copy:(id)sender {
    (void)sender;
    NSResponder* first = [_window firstResponder];

    if ([first isKindOfClass:[NSTextView class]]) {
        NSTextView* tv = (NSTextView*)first;
        [tv copy:nil];
        return;
    }

    if ([first isKindOfClass:[NSTextField class]]) {
        NSTextField* tf = (NSTextField*)first;
        NSText* editor = [_window fieldEditor:NO forObject:tf];
        if (editor) {
            [editor copy:nil];
            return;
        }
    }

    if (first == _tableView || [first isKindOfClass:[NSTableView class]]) {
        NSIndexSet* selected = [_tableView selectedRowIndexes];
        if ([selected count] == 0) return;

        NSMutableArray<NSString*>* lines = [NSMutableArray array];
        [selected enumerateIndexesUsingBlock:^(NSUInteger idx, BOOL* stop) {
            (void)stop;
            if (idx < _entries.size()) {
                [lines addObject:ToNSString(_entries[idx])];
            }
        }];

        NSString* joined = [lines componentsJoinedByString:@"\n"];
        NSPasteboard* pb = [NSPasteboard generalPasteboard];
        [pb clearContents];
        [pb setString:joined forType:NSPasteboardTypeString];
    }
}

- (void)paste:(id)sender {
    (void)sender;
    NSResponder* first = [_window firstResponder];
    if ([first isKindOfClass:[NSTextView class]]) {
        [(NSTextView*)first paste:nil];
        return;
    }
    if ([first isKindOfClass:[NSTextField class]]) {
        NSTextField* tf = (NSTextField*)first;
        NSText* editor = [_window fieldEditor:NO forObject:tf];
        if (editor) {
            [editor paste:nil];
        }
    }
}

- (void)cut:(id)sender {
    (void)sender;
    NSResponder* first = [_window firstResponder];
    if ([first isKindOfClass:[NSTextView class]]) {
        [(NSTextView*)first cut:nil];
        return;
    }
    if ([first isKindOfClass:[NSTextField class]]) {
        NSTextField* tf = (NSTextField*)first;
        NSText* editor = [_window fieldEditor:NO forObject:tf];
        if (editor) {
            [editor cut:nil];
        }
    }
}

- (NSButton*)makeButton:(NSString*)title
                 action:(SEL)action
                  frame:(NSRect)frame {
    NSButton* button = [[NSButton alloc] initWithFrame:frame];
    [button setTitle:title];
    [button setButtonType:NSButtonTypeMomentaryPushIn];
    [button setBezelStyle:NSBezelStyleRounded];
    [button setTarget:self];
    [button setAction:action];
    return button;
}

- (void)applicationDidFinishLaunching:(NSNotification*)notification {
    (void)notification;

    _window = [[NSWindow alloc] initWithContentRect:NSMakeRect(200, 200, 940, 620)
                                          styleMask:(NSWindowStyleMaskTitled |
                                                     NSWindowStyleMaskClosable |
                                                     NSWindowStyleMaskMiniaturizable |
                                                     NSWindowStyleMaskResizable)
                                            backing:NSBackingStoreBuffered
                                              defer:NO];
    [_window setTitle:@"FS-Emulator GUI"];
    [_window makeKeyAndOrderFront:nil];

    NSView* content = [_window contentView];

    NSTextField* imageLabel = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 575, 150, 24)];
    [imageLabel setStringValue:@"Путь к образу"];
    [imageLabel setBezeled:NO];
    [imageLabel setDrawsBackground:NO];
    [imageLabel setEditable:NO];
    [imageLabel setSelectable:NO];
    [content addSubview:imageLabel];

    _imageField = [[NSTextField alloc] initWithFrame:NSMakeRect(170, 572, 520, 28)];
    [_imageField setStringValue:@"disk.fs"];
    [content addSubview:_imageField];

    NSTextField* sizeLabel = [[NSTextField alloc] initWithFrame:NSMakeRect(700, 575, 80, 24)];
    [sizeLabel setStringValue:@"Размер МБ"];
    [sizeLabel setBezeled:NO];
    [sizeLabel setDrawsBackground:NO];
    [sizeLabel setEditable:NO];
    [sizeLabel setSelectable:NO];
    [content addSubview:sizeLabel];

    _sizeField = [[NSTextField alloc] initWithFrame:NSMakeRect(790, 572, 120, 28)];
    [_sizeField setStringValue:@"10"];
    [content addSubview:_sizeField];

    [content addSubview:[self makeButton:@"Создать образ"
                                  action:@selector(createImage:)
                                   frame:NSMakeRect(20, 535, 170, 30)]];
    [content addSubview:[self makeButton:@"Открыть образ"
                                  action:@selector(openImage:)
                                   frame:NSMakeRect(200, 535, 170, 30)]];
    [content addSubview:[self makeButton:@"Закрыть образ"
                                  action:@selector(closeImage:)
                                   frame:NSMakeRect(380, 535, 170, 30)]];
    [content addSubview:[self makeButton:@"Показать ls"
                                  action:@selector(listEntries:)
                                   frame:NSMakeRect(560, 535, 170, 30)]];

    NSTextField* hostPathLabel = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 500, 150, 24)];
    [hostPathLabel setStringValue:@"Путь файла хоста"];
    [hostPathLabel setBezeled:NO];
    [hostPathLabel setDrawsBackground:NO];
    [hostPathLabel setEditable:NO];
    [hostPathLabel setSelectable:NO];
    [content addSubview:hostPathLabel];

    _hostPathField = [[NSTextField alloc] initWithFrame:NSMakeRect(170, 497, 740, 28)];
    [content addSubview:_hostPathField];

    NSTextField* nameLabel = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 462, 150, 24)];
    [nameLabel setStringValue:@"Имя записи"];
    [nameLabel setBezeled:NO];
    [nameLabel setDrawsBackground:NO];
    [nameLabel setEditable:NO];
    [nameLabel setSelectable:NO];
    [content addSubview:nameLabel];

    _nameField = [[NSTextField alloc] initWithFrame:NSMakeRect(170, 459, 430, 28)];
    [content addSubview:_nameField];

    [content addSubview:[self makeButton:@"Создать папку"
                                  action:@selector(createDirectory:)
                                   frame:NSMakeRect(610, 458, 140, 30)]];
    [content addSubview:[self makeButton:@"Создать файл"
                                  action:@selector(createFile:)
                                   frame:NSMakeRect(760, 458, 150, 30)]];

    [content addSubview:[self makeButton:@"Импортировать"
                                  action:@selector(importFile:)
                                   frame:NSMakeRect(610, 423, 140, 30)]];
    [content addSubview:[self makeButton:@"Экспортировать"
                                  action:@selector(exportFile:)
                                   frame:NSMakeRect(760, 423, 150, 30)]];

    [content addSubview:[self makeButton:@"Удалить файл"
                                  action:@selector(deleteFileAction:)
                                   frame:NSMakeRect(610, 388, 140, 30)]];
    [content addSubview:[self makeButton:@"Удалить папку"
                                  action:@selector(deleteDirectoryAction:)
                                   frame:NSMakeRect(760, 388, 150, 30)]];

    NSTextField* pathLabel = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 424, 150, 24)];
    [pathLabel setStringValue:@"Путь директории"];
    [pathLabel setBezeled:NO];
    [pathLabel setDrawsBackground:NO];
    [pathLabel setEditable:NO];
    [pathLabel setSelectable:NO];
    [content addSubview:pathLabel];

    _pathField = [[NSTextField alloc] initWithFrame:NSMakeRect(170, 421, 430, 28)];
    [content addSubview:_pathField];

    [content addSubview:[self makeButton:@"Перейти (cd)"
                                  action:@selector(changeDirectoryAction:)
                                   frame:NSMakeRect(20, 385, 170, 30)]];
    [content addSubview:[self makeButton:@"Вверх (..)"
                                  action:@selector(goUpDirectory:)
                                   frame:NSMakeRect(200, 385, 170, 30)]];
    [content addSubview:[self makeButton:@"В корень (/)"
                                  action:@selector(goRootDirectory:)
                                   frame:NSMakeRect(380, 385, 170, 30)]];

    NSTextField* listLabel = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 360, 230, 24)];
    [listLabel setStringValue:@"Список файлов и папок"];
    [listLabel setBezeled:NO];
    [listLabel setDrawsBackground:NO];
    [listLabel setEditable:NO];
    [listLabel setSelectable:NO];
    [content addSubview:listLabel];

    NSScrollView* listScroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(20, 20, 340, 335)];
    [listScroll setHasVerticalScroller:YES];
    [listScroll setHasHorizontalScroller:NO];

    _tableView = [[NSTableView alloc] initWithFrame:NSMakeRect(0, 0, 340, 335)];
    NSTableColumn* column = [[NSTableColumn alloc] initWithIdentifier:@"entry"];
    [column setWidth:330];
    [_tableView addTableColumn:column];
    [_tableView setHeaderView:nil];
    [_tableView setDelegate:self];
    [_tableView setDataSource:self];
    [_tableView setAllowsEmptySelection:YES];
    [listScroll setDocumentView:_tableView];
    [content addSubview:listScroll];

    NSTextField* logLabel = [[NSTextField alloc] initWithFrame:NSMakeRect(380, 360, 150, 24)];
    [logLabel setStringValue:@"Лог операций"];
    [logLabel setBezeled:NO];
    [logLabel setDrawsBackground:NO];
    [logLabel setEditable:NO];
    [logLabel setSelectable:NO];
    [content addSubview:logLabel];

    NSScrollView* logScroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(380, 20, 530, 335)];
    [logScroll setHasVerticalScroller:YES];
    [logScroll setHasHorizontalScroller:NO];

    _logView = [[NSTextView alloc] initWithFrame:NSMakeRect(0, 0, 530, 335)];
    [_logView setEditable:NO];
    [_logView setSelectable:YES];
    [_logView setFont:[NSFont userFixedPitchFontOfSize:12]];
    [logScroll setDocumentView:_logView];
    [content addSubview:logScroll];

    [self appendLog:"GUI готов. Реализованы create/open/close, import/export, rm/rmdir, ls, cd."];
    [self refreshList];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
    (void)sender;
    return YES;
}

@end

int main(int argc, const char* argv[]) {
    (void)argc;
    (void)argv;
    @autoreleasepool {
        NSApplication* app = [NSApplication sharedApplication];
        AppDelegate* delegate = [[AppDelegate alloc] init];
        [app setDelegate:delegate];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        [app run];
    }
    return 0;
}
