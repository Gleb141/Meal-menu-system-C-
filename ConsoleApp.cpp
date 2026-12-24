#include "ConsoleApp.h"

#include "DayMenu.h"

#include <cmath>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

struct EndOfInput {};

// В Windows читаем символы прямо из консоли, чтобы кириллица доходила
// целиком. Если ввод идёт из файла или канала, там уже ожидаем UTF-8.
bool readInputLine(std::string& line) {
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(input, &mode)) {
        std::wstring wideLine;
        wchar_t buffer[256];
        while (wideLine.empty() || wideLine.back() != L'\n') {
            DWORD size = 0;
            if (!ReadConsoleW(input, buffer, 256, &size, nullptr) || size == 0) {
                return false;
            }
            if (wideLine.empty() && buffer[0] == L'\x1a') { // Ctrl+Z в Windows.
                return false;
            }
            wideLine.append(buffer, size);
        }

        int length = static_cast<int>(wideLine.size());
        int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wideLine.data(), length,
                                       nullptr, 0, nullptr, nullptr);
        if (bytes == 0) {
            throw std::invalid_argument("Не удалось прочитать символы. Повторите ввод.");
        }
        line.resize(bytes);
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wideLine.data(), length,
                            line.data(), bytes, nullptr, nullptr);
        return true;
    }
#endif
    if (std::getline(std::cin, line)) {
        return true;
    }
    return false;
}

// Читаем всю строку, чтобы названия с пробелами вводились как есть.
// Если вход закрыт, выходим из программы и не сохраняем незаконченный ввод.
std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!readInputLine(line)) {
        throw EndOfInput{};
    }
    const std::string whitespace = " \t\r\n";
    std::size_t first = line.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }
    std::size_t last = line.find_last_not_of(whitespace);
    return line.substr(first, last - first + 1);
}

// Повторяем вопрос, если пользователь оставил обязательное поле пустым.
std::string readName(const std::string& prompt) {
    while (true) {
        std::string value = readLine(prompt);
        if (!value.empty()) {
            return value;
        }
        std::cout << "Поле нельзя оставить пустым.\n";
    }
}

// Номер должен быть целым и входить в указанный диапазон. Проверка конца
// строки нужна, чтобы, например, «2abc» не прошло как номер 2.
Id readChoice(const std::string& prompt, Id min, Id max) {
    while (true) {
        std::string line = readLine(prompt);
        // Здесь подходят только цифры. Сначала проверяем строку, потом читаем число.
        if (line.find_first_not_of("0123456789") == std::string::npos) {
            std::istringstream input(line);
            Id number = 0;
            if (input >> number && number >= min && number <= max) {
                return number;
            }
        }
        std::cout << "Введите целое число от " << min << " до " << max << ".\n";
    }
}

// Для дробного количества принимаем и точку, и запятую. В памяти это
// обычное число, а при сохранении используется точка независимо от системы.
double readAmount(const std::string& unit) {
    while (true) {
        std::string line = readLine("Количество (" + unit + "): ");
        for (char& ch : line) {
            if (ch == ',') {
                ch = '.';
            }
        }
        std::istringstream input(line);
        input.imbue(std::locale::classic());
        double amount = 0;
        if (input >> amount && std::isfinite(amount) && amount > 0) {
            std::string extra;
            if (!(input >> extra)) {
                return amount;
            }
        }
        std::cout << "Введите положительное число. Например, 1,5.\n";
    }
}

} // namespace

// Загружаем справочник один раз. Генератор случайных чисел используем
// повторно, когда пользователь просит сформировать ещё одно меню.
ConsoleApp::ConsoleApp(const CookbookStore& store)
    : store_(store), cookbook_(store.load()) {
    std::random_device seed;
    random_.seed(seed());
}

// После каждой команды снова показываем выбор. Ошибки вроде отсутствия
// рецептов выводим рядом с командой, и пользователь может продолжить работу.
void ConsoleApp::run() {
    std::cout << "Книга рецептов и меню на день\n";
    try {
        while (true) {
            std::cout << "\n1. Показать ингредиенты\n"
                         "2. Добавить ингредиент\n"
                         "3. Показать рецепты\n"
                         "4. Добавить рецепт\n"
                         "5. Показать приёмы пищи\n"
                         "6. Добавить приём пищи\n"
                         "7. Добавить рецепт в приём пищи\n"
                         "8. Сформировать меню на день\n"
                         "0. Выход\n";
            Id choice = readChoice("Выберите действие: ", 0, 8);
            try {
                switch (choice) {
                case 0: return;
                case 1: showIngredients(); break;
                case 2: addIngredient(); break;
                case 3: showRecipes(); break;
                case 4: addRecipe(); break;
                case 5: showMeals(); break;
                case 6: addMeal(); break;
                case 7: allowRecipe(); break;
                case 8: showDayMenu(); break;
                }
            } catch (const std::exception& error) {
                std::cout << error.what() << '\n';
            }
        }
    } catch (const EndOfInput&) {
        std::cout << '\n';
    }
}

// Номер рядом с названием понадобится, когда этот ингредиент выбирают
// для рецепта. Единица в скобках подсказывает, что вводить в количестве.
void ConsoleApp::showIngredients() const {
    const std::vector<Ingredient>& ingredients = cookbook_.ingredients();
    if (ingredients.empty()) {
        std::cout << "Список ингредиентов пуст.\n";
        return;
    }
    for (std::size_t i = 0; i < ingredients.size(); ++i) {
        const Ingredient& ingredient = ingredients[i];
        std::cout << i + 1 << ". " << ingredient.name << " (" << ingredient.unit << ")\n";
    }
}

// Готовим запись отдельно и передаём её в справочник после ввода обоих полей.
void ConsoleApp::addIngredient() {
    Ingredient ingredient;
    ingredient.name = readName("Название ингредиента: ");
    ingredient.unit = readName("Единица измерения (например, г, мл, шт.): ");

    Cookbook updated = cookbook_;
    updated.addIngredient(ingredient);
    commit(updated);
    std::cout << "Ингредиент сохранён.\n";
}

// В составе рецепта записаны номера продуктов. По ним находим название
// и единицу измерения перед тем, как вывести состав на экран.
void ConsoleApp::showRecipes() const {
    const std::vector<Recipe>& recipes = cookbook_.recipes();
    if (recipes.empty()) {
        std::cout << "Список рецептов пуст.\n";
        return;
    }
    for (std::size_t i = 0; i < recipes.size(); ++i) {
        const Recipe& recipe = recipes[i];
        std::cout << i + 1 << ". " << recipe.name << '\n';
        for (const RecipeIngredient& item : recipe.ingredients) {
            const Ingredient& ingredient = cookbook_.ingredient(item.ingredientId);
            std::cout << "   " << ingredient.name << " — " << item.amount << ' ' << ingredient.unit << '\n';
        }
        std::cout << "   Приготовление: " << recipe.instructions << '\n';
    }
}

// Сначала узнаём размер состава, затем отдельно спрашиваем номер и
// количество для каждой позиции. При повторном номере просим другой.
void ConsoleApp::addRecipe() {
    Id ingredientCount = cookbook_.ingredients().size();
    if (ingredientCount == 0) {
        std::cout << "Сначала добавьте ингредиенты.\n";
        return;
    }

    Recipe recipe;
    recipe.name = readName("Название рецепта: ");
    showIngredients();
    Id count = readChoice("Сколько ингредиентов в рецепте? ", 1, ingredientCount);
    while (recipe.ingredients.size() < count) {
        Id id = readChoice("Номер ингредиента: ", 1, ingredientCount);
        bool alreadyAdded = false;
        for (const RecipeIngredient& item : recipe.ingredients) {
            if (item.ingredientId == id) {
                alreadyAdded = true;
                break;
            }
        }
        if (alreadyAdded) {
            std::cout << "Этот ингредиент уже указан. Выберите другой номер.\n";
            continue;
        }

        const Ingredient& ingredient = cookbook_.ingredient(id);
        RecipeIngredient item;
        item.ingredientId = id;
        item.amount = readAmount(ingredient.unit);
        recipe.ingredients.push_back(item);
    }
    recipe.instructions = readName("Как приготовить (одной строкой): ");

    Cookbook updated = cookbook_;
    updated.addRecipe(recipe);
    commit(updated);
    std::cout << "Рецепт сохранён.\n";
}

// В каждом приёме показываем блюда, из которых программа может выбрать.
// Пустой список виден сразу, его можно заполнить через пункт 7.
void ConsoleApp::showMeals() const {
    const std::vector<Meal>& meals = cookbook_.meals();
    if (meals.empty()) {
        std::cout << "Список приёмов пищи пуст.\n";
        return;
    }
    for (std::size_t i = 0; i < meals.size(); ++i) {
        const Meal& meal = meals[i];
        std::cout << i + 1 << ". " << meal.name << '\n';
        if (meal.recipeIds.empty()) {
            std::cout << "   Пока нет подходящих рецептов.\n";
        }
        for (Id recipeId : meal.recipeIds) {
            std::cout << "   " << cookbook_.recipe(recipeId).name << '\n';
        }
    }
}

// Приёмы будут выводиться в том порядке, в котором их добавили.
void ConsoleApp::addMeal() {
    std::string name = readName("Название приёма пищи (например, завтрак): ");
    Cookbook updated = cookbook_;
    updated.addMeal(name);
    commit(updated);
    std::cout << "Приём пищи сохранён. Добавить к нему блюдо можно в пункте 7.\n";
}

// Сначала выбираем приём пищи, потом один из сохранённых рецептов.
// Сам рецепт остаётся в справочнике, в списке приёма хранится его номер.
void ConsoleApp::allowRecipe() {
    Id mealCount = cookbook_.meals().size();
    Id recipeCount = cookbook_.recipes().size();
    if (mealCount == 0 || recipeCount == 0) {
        std::cout << "Сначала добавьте приём пищи и рецепт.\n";
        return;
    }

    showMeals();
    Id meal = readChoice("Номер приёма пищи: ", 1, mealCount);
    showRecipes();
    Id recipe = readChoice("Номер рецепта: ", 1, recipeCount);

    Cookbook updated = cookbook_;
    updated.allowRecipe(meal, recipe);
    commit(updated);
    std::cout << "Рецепт добавлен в приём пищи.\n";
}

// Сначала подбираем блюда для целого дня, потом печатаем все пары
// «приём пищи — блюдо» в порядке приёмов.
void ConsoleApp::showDayMenu() {
    DayMenu menu(cookbook_, random_);
    std::cout << "\nМеню на день\n";
    for (const MenuEntry& entry : menu.entries()) {
        const Meal& meal = cookbook_.meal(entry.mealId);
        const Recipe& recipe = cookbook_.recipe(entry.recipeId);
        std::cout << meal.name << " — " << recipe.name << '\n';
    }
}

// Сначала пишем изменённую копию в файл. Если запись не получилась,
// в программе остаётся та же версия справочника, что была до команды.
void ConsoleApp::commit(Cookbook& updated) {
    store_.save(updated);
    std::swap(cookbook_, updated); // Меняем готовые справочники местами без копирования.
}
