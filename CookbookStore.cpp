#include "CookbookStore.h"

#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace {

// I — ингредиент, R — рецепт, M — приём пищи. Номера записей задаёт
// порядок строк каждого типа. У версии свой номер на случай смены формата.
constexpr char fileHeader[] = "MEAL_PLANNER 1";

// Пропускаем пробелы между полями и смотрим, остались ли данные в строке.
bool hasMoreFields(std::istream& line) {
    line >> std::ws;
    return !line.eof();
}

// В кавычках могут быть пробелы, кавычки и обратная косая черта.
// Манипулятор quoted сам разбирает экранирование этих символов.
std::string readText(std::istream& line) {
    line >> std::ws;
    std::string value;
    if (line.peek() != '"' || !(line >> std::quoted(value))) {
        throw std::invalid_argument("Ожидалась строка в кавычках.");
    }
    return value;
}

// Номер в файле записывается цифрами. Проверяем весь фрагмент, чтобы
// отрицательное значение или число с буквами не превратилось в номер.
Id readId(std::istream& line) {
    std::string token;
    line >> token;
    if (token.find_first_not_of("0123456789") != std::string::npos) {
        throw std::invalid_argument("Ожидался положительный целый номер.");
    }

    std::istringstream input(token);
    Id id = 0;
    if (!(input >> id) || id == 0) {
        throw std::invalid_argument("Ожидался положительный целый номер.");
    }
    return id;
}

// Загружаем одну запись через те же методы справочника, что и при вводе
// с клавиатуры. Так ссылки и количества проверяются и для данных из файла.
void readRecord(const std::string& record, Cookbook& cookbook) {
    std::istringstream line(record);
    line.imbue(std::locale::classic());
    char kind = '\0';
    line >> kind;

    switch (kind) {
    case 'I': {
        Ingredient ingredient;
        ingredient.name = readText(line);
        ingredient.unit = readText(line);
        if (hasMoreFields(line)) {
            throw std::invalid_argument("Лишние символы в записи ингредиента.");
        }
        cookbook.addIngredient(ingredient);
        break;
    }
    case 'R': {
        Recipe recipe;
        recipe.name = readText(line);
        recipe.instructions = readText(line);
        // После описания идут пары из номера ингредиента и количества.
        while (hasMoreFields(line)) {
            RecipeIngredient item;
            item.ingredientId = readId(line);
            if (!(line >> item.amount)) {
                throw std::invalid_argument("Не удалось прочитать количество ингредиента.");
            }
            recipe.ingredients.push_back(item);
        }
        cookbook.addRecipe(recipe);
        break;
    }
    case 'M': {
        std::string name = readText(line);
        cookbook.addMeal(name);
        Id mealId = cookbook.meals().size();
        while (hasMoreFields(line)) {
            Id recipeId = readId(line);
            cookbook.allowRecipe(mealId, recipeId);
        }
        break;
    }
    default:
        throw std::invalid_argument("Неизвестный тип записи.");
    }
}

// Записываем ингредиенты и рецепты раньше тех записей, которые на них
// ссылаются. При чтении можно сразу проверить, что номер есть в справочнике.
void writeRecords(std::ostream& output, const Cookbook& cookbook) {
    output.imbue(std::locale::classic());
    output << std::setprecision(std::numeric_limits<double>::max_digits10);
    output << fileHeader << '\n';

    for (const Ingredient& ingredient : cookbook.ingredients()) {
        output << "I " << std::quoted(ingredient.name) << ' ' << std::quoted(ingredient.unit) << '\n';
    }
    for (const Recipe& recipe : cookbook.recipes()) {
        output << "R " << std::quoted(recipe.name) << ' ' << std::quoted(recipe.instructions);
        for (const RecipeIngredient& item : recipe.ingredients) {
            output << ' ' << item.ingredientId << ' ' << item.amount;
        }
        output << '\n';
    }
    for (const Meal& meal : cookbook.meals()) {
        output << "M " << std::quoted(meal.name);
        for (Id recipeId : meal.recipeIds) {
            output << ' ' << recipeId;
        }
        output << '\n';
    }
}

} // namespace

// Путь задаётся при создании хранилища, поэтому интерфейсу консоли
// не приходится передавать имя файла при каждой операции.
TextCookbookStore::TextCookbookStore(const std::filesystem::path& path) : path_(path) {}

// При первом запуске файла ещё нет. Если он уже существует, ошибка
// чтения или неверная запись останавливает загрузку всего справочника.
Cookbook TextCookbookStore::load() const {
    if (!std::filesystem::exists(path_)) {
        return Cookbook();
    }

    std::ifstream input(path_);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл данных для чтения.");
    }

    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("Не удалось прочитать заголовок файла данных.");
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back(); // Принимаем файлы как с Windows, так и с Unix-переводами строк.
    }
    if (line != fileHeader) {
        throw std::runtime_error("Файл данных имеет неизвестный формат или версию.");
    }

    Cookbook cookbook;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        try {
            readRecord(line, cookbook);
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error("Ошибка в файле данных, строка " + std::to_string(lineNumber)
                                     + ". " + error.what());
        }
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Не удалось дочитать файл данных.");
    }
    return cookbook;
}

// Сначала полностью записываем новый файл рядом со старым. Только после
// успешного закрытия подменяем файл данных, чтобы сбой записи его не обнулил.
void TextCookbookStore::save(const Cookbook& cookbook) const {
    std::random_device random;
    std::filesystem::path temporary = path_;
    temporary += "." + std::to_string(random()) + ".tmp";
    try {
        std::ofstream output(temporary);
        if (!output) {
            throw std::runtime_error("Не удалось открыть временный файл для записи.");
        }

        writeRecords(output, cookbook);
        output.close();
        if (!output) {
            throw std::runtime_error("Не удалось полностью записать данные.");
        }

        std::error_code error;
        std::filesystem::rename(temporary, path_, error);
        if (error) {
            throw std::runtime_error("Не удалось заменить файл данных. Предыдущий файл сохранён.");
        }
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}
