#ifndef CONSOLE_APP_H
#define CONSOLE_APP_H

#include "CookbookStore.h"

#include <random>

class ConsoleApp {
public:
    explicit ConsoleApp(const CookbookStore& store); // Загружает сохранённые данные при запуске.
    void run();                                      // Показывает команды и обрабатывает выбор пользователя.

private:
    void showIngredients() const; // Выводит ингредиенты с номерами и единицами измерения.
    void addIngredient();         // Спрашивает название продукта и в чём его измерять.
    void showRecipes() const;     // Показывает названия, состав и способ приготовления.
    void addRecipe();             // Собирает состав рецепта по номерам ингредиентов.
    void showMeals() const;       // Выводит приёмы пищи вместе с подходящими рецептами.
    void addMeal();               // Создаёт приём пищи с введённым названием.
    void allowRecipe();           // Привязывает существующий рецепт к приёму пищи.
    void showDayMenu();           // Формирует и печатает меню на день.
    void commit(Cookbook& updated); // Сохраняет изменения и обновляет рабочий справочник.

    const CookbookStore& store_;
    Cookbook cookbook_;
    std::mt19937 random_;
};

#endif
