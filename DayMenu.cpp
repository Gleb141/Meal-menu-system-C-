#include "DayMenu.h"

#include <stdexcept>

// Обходим приёмы в порядке добавления. Для каждого берём случайный рецепт
// из его списка: у всех вариантов в списке одинаковый шанс попасть в меню.
DayMenu::DayMenu(const Cookbook& cookbook, std::mt19937& random) {
    const std::vector<Meal>& meals = cookbook.meals();
    if (meals.empty()) {
        throw std::invalid_argument("Сначала добавьте хотя бы один приём пищи.");
    }
    for (const Meal& meal : meals) {
        if (meal.recipeIds.empty()) {
            throw std::invalid_argument("Добавьте хотя бы один рецепт для приёма пищи «" + meal.name + "».");
        }
    }

    // Проверили все списки, теперь можно подбирать блюда без пропусков.
    for (std::size_t i = 0; i < meals.size(); ++i) {
        const std::vector<Id>& choices = meals[i].recipeIds;
        std::uniform_int_distribution<Id> pickIndex(0, choices.size() - 1);
        Id index = pickIndex(random);

        MenuEntry entry;
        entry.mealId = i + 1;
        entry.recipeId = choices[index];
        entries_.push_back(entry);
    }
}

// Каждый элемент содержит номера приёма и блюда, общие для меню и справочника.
const std::vector<MenuEntry>& DayMenu::entries() const {
    return entries_;
}
