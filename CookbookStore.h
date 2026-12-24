#ifndef COOKBOOK_STORE_H
#define COOKBOOK_STORE_H

#include "Cookbook.h"

#include <filesystem>

// Консоль работает с этим интерфейсом. Как и куда сохранять данные,
// определяет конкретный класс хранилища.
class CookbookStore {
public:
    virtual ~CookbookStore() = default;                   // Позволяет удалять хранилище через указатель на базовый класс.
    virtual Cookbook load() const = 0;                    // Загружает справочник при запуске.
    virtual void save(const Cookbook& cookbook) const = 0; // Сохраняет справочник после изменения.
};

class TextCookbookStore final : public CookbookStore {
public:
    explicit TextCookbookStore(const std::filesystem::path& path); // Запоминает путь к файлу данных.
    Cookbook load() const override;                         // Читает текстовый файл и проверяет записи.
    void save(const Cookbook& cookbook) const override;     // Записывает данные и заменяет предыдущий файл.

private:
    std::filesystem::path path_;
};

#endif
