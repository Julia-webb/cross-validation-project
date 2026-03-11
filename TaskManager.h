/**
 * @file TaskManager.h
 * @brief Класс для управления коллекцией задач
 * @author Дурягина Юлия
 * @date 2026
 *
 * Реализует паттерн "Контейнер" для хранения и управления задачами.
 * Использует полиморфизм через vector<unique_ptr<Task>>.
 * Обеспечивает сохранение и загрузку в JSON.
 */

#pragma once

#include "Task.h"
#include "ClassificationTask.h"
#include <vector>
#include <memory>
#include <algorithm>
#include <fstream>
#include <numeric>
#include <iomanip>
#include <sstream>
#include <windows.h>  // Для MultiByteToWideChar (конвертация кодировок)

 /**
  * @class TaskManager
  * @brief Менеджер задач
  *
  * Хранит все задачи в полиморфном контейнере.
  * Предоставляет методы для управления задачами:
  * - Добавление
  * - Выполнение
  * - Просмотр
  * - Статистика
  * - Сохранение/загрузка
  */
class TaskManager {
private:
    std::vector<std::unique_ptr<Task>> tasks;  ///< Полиморфный контейнер задач
    int next_id;                                ///< Следующий свободный ID

public:
    TaskManager() : next_id(1) {}

    ~TaskManager() = default;

    // Запрет копирования
    TaskManager(const TaskManager&) = delete;
    TaskManager& operator=(const TaskManager&) = delete;

    // Разрешаем перемещение
    TaskManager(TaskManager&&) = default;
    TaskManager& operator=(TaskManager&&) = default;

    /// @return Следующий свободный ID и увеличивает счётчик
    int get_next_id() {
        return next_id++;
    }

    /**
     * @brief Добавление задачи в контейнер
     * @param task Умный указатель на задачу
     *
     * Перемещает задачу в вектор.
     */
    void add_task(std::unique_ptr<Task> task) {
        tasks.push_back(std::move(task));
    }

    /**
     * @brief Выполнение задачи по ID
     * @param id Идентификатор задачи
     *
     * Находит задачу и вызывает её метод execute().
     * Если задача является ClassificationTask, выводит результаты.
     */
    void run_task(int id) {
        for (auto& task : tasks) {
            if (task->get_id() == id) {
                try {
                    std::cout << "Выполнение задачи " << id << "...\n";
                    task->execute();
                    std::cout << "Задача выполнена.\n";

                    auto* class_task = dynamic_cast<ClassificationTask*>(task.get());
                    if (class_task) {
                        class_task->print_results();
                    }
                }
                catch (const std::exception& e) {
                    std::cerr << "Ошибка: " << e.what() << "\n";
                }
                return;
            }
        }
        std::cout << "Задача не найдена.\n";
    }

    /**
     * @brief Выполнение всех ожидающих задач
     *
     * Перебирает все задачи со статусом PENDING и выполняет их.
     */
    void run_all_pending() {
        for (auto& task : tasks) {
            if (task->get_status() == TaskStatus::PENDING) {
                try {
                    std::cout << "Выполнение задачи " << task->get_id() << "...\n";
                    task->execute();
                }
                catch (const std::exception& e) {
                    std::cerr << "Ошибка: " << e.what() << "\n";
                }
            }
        }
    }

    /**
     * @brief Вывод всех задач
     *
     * Показывает ID, статус и описание каждой задачи.
     */
    void show_all() const {
        if (tasks.empty()) {
            std::cout << "Нет задач.\n";
            return;
        }

        std::cout << "\n===== ВСЕ ЗАДАЧИ =====\n";

        for (const auto& task : tasks) {
            std::cout << "ID: " << task->get_id()
                << ", Статус: " << task->get_status_string()
                << ", Описание: " << task->get_description() << "\n";
        }
    }

    /**
     * @brief Вывод задач с определённым статусом
     * @param status Статус для фильтрации
     */
    void show_by_status(TaskStatus status) const {
        std::cout << "\n===== ЗАДАЧИ СО СТАТУСОМ "
            << Task::status_to_string(status) << " =====\n";

        bool found = false;
        for (const auto& task : tasks) {
            if (task->get_status() == status) {
                std::cout << "ID: " << task->get_id()
                    << ", Описание: " << task->get_description() << "\n";
                found = true;
            }
        }

        if (!found) {
            std::cout << "Задачи не найдены.\n";
        }
    }

    /**
     * @brief Вывод статистики по задачам
     *
     * Показывает:
     * - Общее количество задач
     * - Количество по статусам
     * - Среднее время выполнения завершённых задач
     */
    void show_statistics() const {
        std::cout << "\n===== СТАТИСТИКА =====\n";

        int total = static_cast<int>(tasks.size());
        int pending = 0, completed = 0, failed = 0;
        std::vector<double> durations;

        for (const auto& task : tasks) {
            switch (task->get_status()) {
            case TaskStatus::PENDING:
                pending++;
                break;
            case TaskStatus::COMPLETED:
                completed++;
                durations.push_back(task->get_duration_seconds());
                break;
            case TaskStatus::FAILED:
                failed++;
                break;
            default:
                break;
            }
        }

        std::cout << "Всего: " << total << "\n";
        std::cout << "В ожидании: " << pending << "\n";
        std::cout << "Завершено: " << completed << "\n";
        std::cout << "Ошибок: " << failed << "\n";

        if (!durations.empty()) {
            double sum = std::accumulate(durations.begin(), durations.end(), 0.0);
            double avg = sum / durations.size();

            std::cout << "Среднее время: " << std::fixed << std::setprecision(3)
                << avg << " с\n";
        }

        std::cout << "=====================\n";
    }

    /**
     * @brief Сохранение всех задач в JSON-файл
     * @param filename Имя файла
     *
     * Конвертирует русские символы в UTF-8 для корректного сохранения.
     */
    void save_to_file(const std::string& filename) const {
        try {
            nlohmann::json j;
            j["tasks"] = nlohmann::json::array();

            for (const auto& task : tasks) {
                j["tasks"].push_back(task->to_json());
            }

            std::ofstream file(filename);
            if (!file.is_open()) {
                throw std::runtime_error("Не удалось открыть файл для записи");
            }

            // Конвертируем русские символы перед сохранением
            std::string json_str = j.dump(2);

            // Конвертируем из Windows-1251 в UTF-8
            int len = MultiByteToWideChar(1251, 0, json_str.c_str(), -1, NULL, 0);
            std::wstring wstr(len, 0);
            MultiByteToWideChar(1251, 0, json_str.c_str(), -1, &wstr[0], len);

            len = WideCharToMultiByte(65001, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
            std::string utf8_str(len, 0);
            WideCharToMultiByte(65001, 0, wstr.c_str(), -1, &utf8_str[0], len, NULL, NULL);

            file << utf8_str;
            file.close();

            std::cout << "Задачи сохранены в файл: " << filename << "\n";
        }
        catch (const std::exception& e) {
            std::cerr << "Ошибка при сохранении: " << e.what() << "\n";
            throw;
        }
    }

    /**
     * @brief Загрузка задач из JSON-файла
     * @param filename Имя файла
     *
     * Конвертирует UTF-8 обратно в Windows-1251 для корректной работы.
     * Использует фабричный метод для создания задач нужного типа.
     */
    void load_from_file(const std::string& filename) {
        try {
            std::ifstream file(filename);
            if (!file.is_open()) {
                throw std::runtime_error("Не удалось открыть файл для чтения");
            }

            // Читаем UTF-8 и конвертируем в Windows-1251
            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string utf8_str = buffer.str();
            file.close();

            // Конвертируем из UTF-8 в Windows-1251
            int len = MultiByteToWideChar(65001, 0, utf8_str.c_str(), -1, NULL, 0);
            std::wstring wstr(len, 0);
            MultiByteToWideChar(65001, 0, utf8_str.c_str(), -1, &wstr[0], len);

            len = WideCharToMultiByte(1251, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
            std::string win1251_str(len, 0);
            WideCharToMultiByte(1251, 0, wstr.c_str(), -1, &win1251_str[0], len, NULL, NULL);

            nlohmann::json j = nlohmann::json::parse(win1251_str);

            tasks.clear();

            for (const auto& task_json : j["tasks"]) {
                std::string type = task_json["type"];

                if (type == "ClassificationTask") {
                    tasks.push_back(std::make_unique<ClassificationTask>(task_json));
                }
            }

            // Обновляем next_id
            next_id = 1;
            for (const auto& task : tasks) {
                if (task->get_id() >= next_id) {
                    next_id = task->get_id() + 1;
                }
            }

            std::cout << "Загружено " << tasks.size() << " задач из файла: " << filename << "\n";
        }
        catch (const std::exception& e) {
            std::cerr << "Ошибка при загрузке: " << e.what() << "\n";
            throw;
        }
    }
};