#include "Cookbook.h"

#include <cmath>
#include <stdexcept>

namespace {

// Пустая строка и управляющие символы здесь недопустимы. В частности,
// перевод строки внутри поля испортил бы запись в текстовом файле.
void checkText(const std::string& value, const char* field) {
    if (value.find_first_not_of(" \t") == std::string::npos) {
        throw std::invalid_argument(std::string(field) + " не может быть пустым.");
    }
    for (unsigned char ch : value) {
        if (ch < 32 || ch == 127) {
            throw std::invalid_argument(std::string(field) + " содержит управляющий символ.");
        }
    }
}

// Преобразуем номер, который видит пользователь, в индекс вектора.
std::size_t indexFor(Id id, std::size_t size, const char* error) {
    if (id == 0 || id > size) {
        throw std::invalid_argument(error);
    }
    return id - 1;
}

} // namespace

// Единица измерения хранится у самого ингредиента, чтобы все рецепты
// по одному и тому же продукту использовали одинаковую единицу.
void Cookbook::addIngredient(const Ingredient& ingredient) {
    checkText(ingredient.name, "Название ингредиента");
    checkText(ingredient.unit, "Поле единицы измерения");
    ingredients_.push_back(ingredient);
}

// Сначала проверяем весь состав. Для одного продукта нужна одна позиция
// с общим количеством. Только после проверки переносим рецепт в справочник.
void Cookbook::addRecipe(const Recipe& recipe) {
    checkText(recipe.name, "Название рецепта");
    checkText(recipe.instructions, "Описание приготовления");
    if (recipe.ingredients.empty()) {
        throw std::invalid_argument("В рецепте должен быть хотя бы один ингредиент.");
    }

    for (std::size_t i = 0; i < recipe.ingredients.size(); ++i) {
        const RecipeIngredient& item = recipe.ingredients[i];
        ingredient(item.ingredientId); // Проверяем, есть ли продукт в справочнике.
        if (!std::isfinite(item.amount) || item.amount <= 0) {
            throw std::invalid_argument("Количество ингредиента должно быть положительным числом.");
        }

        // Сравниваем текущий продукт с теми, которые уже прошли проверку.
        for (std::size_t j = 0; j < i; ++j) {
            if (recipe.ingredients[j].ingredientId == item.ingredientId) {
                throw std::invalid_argument("Один ингредиент указан в рецепте несколько раз.");
            }
        }
    }
    recipes_.push_back(recipe);
}

// Список блюд можно заполнить позже, когда появятся подходящие рецепты.
void Cookbook::addMeal(const std::string& name) {
    checkText(name, "Название приёма пищи");
    Meal newMeal;
    newMeal.name = name;
    meals_.push_back(newMeal);
}

// Один рецепт может подходить, например, и на завтрак, и на ужин.
// В пределах одного приёма добавляем его только один раз.
void Cookbook::allowRecipe(Id mealId, Id recipeId) {
    std::size_t index = indexFor(mealId, meals_.size(), "Такого приёма пищи нет.");
    Meal& selected = meals_[index];
    recipe(recipeId); // Проверяем номер рецепта перед изменением списка.
    for (Id existingRecipe : selected.recipeIds) {
        if (existingRecipe == recipeId) {
            throw std::invalid_argument("Этот рецепт уже добавлен в приём пищи.");
        }
    }
    selected.recipeIds.push_back(recipeId);
}

// Список нужен консоли для вывода и хранилищу для записи в файл.
const std::vector<Ingredient>& Cookbook::ingredients() const {
    return ingredients_;
}

// Ссылку отдаём только для чтения, чтобы состав менялся через методы справочника.
const std::vector<Recipe>& Cookbook::recipes() const {
    return recipes_;
}

// Порядок в этом списке задаёт порядок приёмов пищи в меню.
const std::vector<Meal>& Cookbook::meals() const {
    return meals_;
}

// По номеру рецепта и номеру продукта можно обращаться к разным справочникам.
const Ingredient& Cookbook::ingredient(Id id) const {
    std::size_t index = indexFor(id, ingredients_.size(), "Такого ингредиента нет.");
    return ingredients_[index];
}

// Этот метод также используют для проверки ссылок на рецепты при загрузке.
const Recipe& Cookbook::recipe(Id id) const {
    std::size_t index = indexFor(id, recipes_.size(), "Такого рецепта нет.");
    return recipes_[index];
}

// Возвращаем название приёма и номера подходящих рецептов в одной записи.
const Meal& Cookbook::meal(Id id) const {
    std::size_t index = indexFor(id, meals_.size(), "Такого приёма пищи нет.");
    return meals_[index];
}
