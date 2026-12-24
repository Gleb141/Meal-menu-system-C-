#include "ConsoleApp.h"
#include "CookbookStore.h"

#include <exception>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

// Здесь связываем консоль и файловое хранилище. При ошибке загрузки
// показываем причину и выходим, чтобы случайно не затереть данные.
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); // Русский текст в исходниках и в файле записан в UTF-8.
#endif
    try {
        TextCookbookStore store("cookbook.txt");
        ConsoleApp app(store);
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
