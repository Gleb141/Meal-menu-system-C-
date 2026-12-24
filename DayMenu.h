#ifndef DAY_MENU_H
#define DAY_MENU_H

#include "Cookbook.h"

#include <random>
#include <vector>

struct MenuEntry {
    Id mealId;
    Id recipeId;
};

class DayMenu {
public:
    DayMenu(const Cookbook& cookbook, std::mt19937& random); // Подбирает по одному блюду на каждый приём пищи.
    const std::vector<MenuEntry>& entries() const;           // Возвращает подобранные пары для вывода.

private:
    std::vector<MenuEntry> entries_;
};

#endif
