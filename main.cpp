/**
 * @file main.cpp
 * @brief Главный файл программы с консольным меню
 * @author Дурягина Юлия
 * @date 2026
 *
 * Система управления задачами с поддержкой кросс-валидации классификатора.
 * Реализует пользовательский интерфейс с меню из 9 пунктов.
 * Обрабатывает ввод пользователя и исключительные ситуации.
 */

#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <iostream>
#include <string>
#include <limits>
#include <locale>
#include <windows.h>

#include "TaskManager.h"

 // Встроенные датасеты для тестирования
const std::string DATASET_IRIS =
"5.1,3.5,1.4,0.2,0\n"
"4.9,3.0,1.4,0.2,0\n"
"4.7,3.2,1.3,0.2,0\n"
"7.0,3.2,4.7,1.4,1\n"
"6.4,3.2,4.5,1.5,1\n"
"6.9,3.1,4.9,1.5,1\n"
"6.3,3.3,6.0,2.5,2\n"
"5.8,2.7,5.1,1.9,2\n"
"7.1,3.0,5.9,2.1,2\n";

const std::string DATASET_SIMPLE =
"1.0,2.0,0\n"
"1.5,1.8,0\n"
"1.2,2.2,0\n"
"5.0,4.0,1\n"
"5.5,4.5,1\n"
"4.8,4.2,1\n";

/**
 * @brief Очистка буфера ввода после ошибки
 */
void clear_input() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

/**
 * @brief Получение строки от пользователя
 * @param prompt Приглашение для ввода
 * @return Введённая строка
 */
std::string get_string(const std::string& prompt) {
    std::string value;
    std::cout << prompt;
    std::getline(std::cin, value);
    return value;
}

/**
 * @brief Получение целого числа от пользователя
 * @param prompt Приглашение для ввода
 * @return Введённое число
 *
 * Обрабатывает ошибки ввода (если введено не число).
 */
int get_int(const std::string& prompt) {
    int value;
    std::cout << prompt;
    while (!(std::cin >> value)) {
        std::cout << "Ошибка! Введите число: ";
        clear_input();
    }
    clear_input();
    return value;
}

/**
 * @brief Фильтрация строки для разрешения только английских символов
 * @param input Входная строка
 * @return Строка только с английскими буквами, цифрами и пробелами
 *
 * Используется для предотвращения проблем с кодировками.
 */
std::string filter_english_only(const std::string& input) {
    std::string result;
    for (char c : input) {
        if ((c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == ' ' ||
            c == '-') {
            result += c;
        }
    }
    return result;
}

/**
 * @brief Создание новой задачи классификации
 * @param manager Менеджер задач
 *
 * Запрашивает у пользователя параметры:
 * - Описание задачи
 * - Количество блоков k
 * - Тип датасета
 */
void create_task(TaskManager& manager) {
    std::cout << "\n=== СОЗДАНИЕ ЗАДАЧИ ===\n";

    std::cout << "Описание задачи (английские буквы): ";
    std::string desc;
    std::getline(std::cin, desc);

    // Фильтруем только английские символы
    desc = filter_english_only(desc);

    int k = get_int("Количество блоков (k) [2-10]: ");
    if (k < 2 || k > 10) {
        std::cout << "Неверное значение, установлено k=5\n";
        k = 5;
    }

    std::cout << "\nВыберите датасет:\n";
    std::cout << "1. Ирисы (3 класса)\n";
    std::cout << "2. Простой (2 класса)\n";

    int choice = get_int("Ваш выбор: ");

    std::string dataset;
    if (choice == 1) {
        dataset = DATASET_IRIS;
        std::cout << "Выбран датасет ирисов\n";
    }
    else {
        dataset = DATASET_SIMPLE;
        std::cout << "Выбран простой датасет\n";
    }

    try {
        int id = manager.get_next_id();
        auto task = std::make_unique<ClassificationTask>(id, desc, k, dataset);
        manager.add_task(std::move(task));
        std::cout << "Задача создана с ID " << id << "\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
    }
}

/**
 * @brief Точка входа в программу
 * @return 0 при успешном завершении
 *
 * Реализует главный цикл программы с меню.
 */
int main() {
    // Настройка русского языка для консоли
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    setlocale(LC_ALL, "Russian");
    system("chcp 1251 > nul");
    system("cls");

    TaskManager manager;
    bool running = true;

    std::cout << "================================\n";
    std::cout << "  КРОСС-ВАЛИДАЦИЯ КЛАССИФИКАТОРА\n";
    std::cout << "================================\n";

    while (running) {
        try {
            std::cout << "\n===== МЕНЮ =====\n";
            std::cout << "1. Добавить задачу\n";
            std::cout << "2. Показать все задачи\n";
            std::cout << "3. Показать по статусу\n";
            std::cout << "4. Выполнить задачу\n";
            std::cout << "5. Выполнить все\n";
            std::cout << "6. Статистика\n";
            std::cout << "7. Сохранить\n";
            std::cout << "8. Загрузить\n";
            std::cout << "9. Выход\n";

            int choice = get_int("Ваш выбор: ");

            switch (choice) {
            case 1:
                create_task(manager);
                break;

            case 2:
                manager.show_all();
                break;

            case 3: {
                std::cout << "Статус: 1-PENDING, 2-COMPLETED, 3-FAILED\n";
                int s = get_int("Выберите: ");
                TaskStatus status;
                if (s == 1) status = TaskStatus::PENDING;
                else if (s == 2) status = TaskStatus::COMPLETED;
                else status = TaskStatus::FAILED;
                manager.show_by_status(status);
                break;
            }

            case 4: {
                int id = get_int("ID задачи: ");
                manager.run_task(id);
                break;
            }

            case 5:
                manager.run_all_pending();
                break;

            case 6:
                manager.show_statistics();
                break;

            case 7: {
                std::string file = get_string("Имя файла: ");
                manager.save_to_file(file);
                break;
            }

            case 8: {
                std::string file = get_string("Имя файла: ");
                manager.load_from_file(file);
                break;
            }

            case 9:
                std::cout << "До свидания!\n";
                running = false;
                break;

            default:
                std::cout << "Неверный выбор\n";
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Ошибка: " << e.what() << "\n";
        }
    }

    std::cout << "\nНажмите Enter для выхода...";
    std::cin.get();

    return 0;
}