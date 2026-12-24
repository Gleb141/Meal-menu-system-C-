#ifndef COOKBOOK_H
#define COOKBOOK_H

#include <cstddef>
#include <string>
#include <vector>

using Id = std::size_t;

struct Ingredient {
    std::string name;
    std::string unit;
};

// В рецепте хранится номер ингредиента из справочника и его количество.
struct RecipeIngredient {
    Id ingredientId;
    double amount;
};

struct Recipe {
    std::string name;
    std::string instructions;
    std::vector<RecipeIngredient> ingredients;
};

struct Meal {
    std::string name;
    std::vector<Id> recipeIds;
};

// Номера записей начинаются с 1. Новые записи добавляются в конец,
// поэтому номера уже добавленных записей сохраняются при загрузке из файла.
class Cookbook {
public:
    void addIngredient(const Ingredient& ingredient); // Добавляет продукт с его единицей измерения.
    void addRecipe(const Recipe& recipe);             // Проверяет состав и добавляет рецепт.
    void addMeal(const std::string& name);            // Создаёт приём пищи с пустым списком блюд.
    void allowRecipe(Id mealId, Id recipeId);          // Добавляет рецепт в список блюд приёма пищи.

    const std::vector<Ingredient>& ingredients() const; // Возвращает список ингредиентов для просмотра.
    const std::vector<Recipe>& recipes() const;         // Возвращает список рецептов для просмотра.
    const std::vector<Meal>& meals() const;             // Возвращает приёмы пищи в порядке добавления.

    const Ingredient& ingredient(Id id) const; // Находит ингредиент по номеру.
    const Recipe& recipe(Id id) const;          // Находит рецепт по номеру.
    const Meal& meal(Id id) const;              // Находит приём пищи по номеру.

private:
    std::vector<Ingredient> ingredients_;
    std::vector<Recipe> recipes_;
    std::vector<Meal> meals_;
};

#endif
