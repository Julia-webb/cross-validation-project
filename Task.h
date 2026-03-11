/**
 * @file Task.h
 * @brief Базовый абстрактный класс для всех задач
 * @author Дурягина Юлия
 * @date 2026
 *
 * Класс Task определяет интерфейс для всех типов задач в системе.
 * Содержит общие поля: id, описание, статус, временные метки и лог.
 * Использует RAII для управления ресурсами и запрещает копирование.
 */

#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <iomanip>
#include <sstream>
#include <nlohmann/json.hpp>

 /**
  * @enum TaskStatus
  * @brief Возможные состояния задачи в жизненном цикле
  */
enum class TaskStatus {
    PENDING,   ///< Задача создана, но ещё не выполнялась
    RUNNING,   ///< Задача выполняется в данный момент
    COMPLETED, ///< Задача успешно завершена
    FAILED     ///< Задача завершилась с ошибкой
};

/**
 * @class Task
 * @brief Абстрактный базовый класс для всех задач
 *
 * Содержит общую для всех задач функциональность:
 * - Управление статусом
 * - Временные метки создания и завершения
 * - Логирование этапов выполнения
 * - Сериализация в JSON
 */
class Task {
protected:
    int id;                                      ///< Уникальный идентификатор задачи
    std::string description;                      ///< Описание задачи
    TaskStatus status;                            ///< Текущий статус
    std::chrono::system_clock::time_point created_at;  ///< Время создания
    std::chrono::system_clock::time_point completed_at; ///< Время завершения
    std::vector<std::string> log;                  ///< Лог выполнения

public:
    /**
     * @brief Конструктор с параметрами
     * @param id Уникальный идентификатор
     * @param desc Описание задачи
     *
     * Автоматически фиксирует время создания и добавляет запись в лог.
     */
    Task(int id, const std::string& desc)
        : id(id), description(desc), status(TaskStatus::PENDING) {
        created_at = std::chrono::system_clock::now();
        log.push_back("Task " + std::to_string(id) + " created");
    }

    virtual ~Task() = default;  ///< Виртуальный деструктор для полиморфизма

    // Запрет копирования (для unique_ptr)
    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;

    // Разрешаем перемещение
    Task(Task&&) = default;
    Task& operator=(Task&&) = default;

    /**
     * @brief Чисто виртуальный метод выполнения задачи
     *
     * Содержит основную логику конкретной задачи.
     * Должен менять статус и заполнять результаты.
     */
    virtual void execute() = 0;

    /**
     * @brief Получить описание задачи
     * @return Строка с описанием
     */
    std::string get_description() const {
        return description;
    }

    /**
     * @brief Сериализация задачи в JSON
     * @return JSON-объект со всеми полями задачи
     *
     * Формат даты: ISO 8601 (YYYY-MM-DDTHH:MM:SSZ)
     */
    virtual nlohmann::json to_json() const {
        nlohmann::json j;
        j["id"] = id;
        j["description"] = description;
        j["status"] = get_status_string();

        auto created_time_t = std::chrono::system_clock::to_time_t(created_at);
        struct tm timeinfo;
        gmtime_s(&timeinfo, &created_time_t);
        std::stringstream ss;
        ss << std::put_time(&timeinfo, "%Y-%m-%dT%H:%M:%SZ");
        j["created_at"] = ss.str();

        if (status == TaskStatus::COMPLETED || status == TaskStatus::FAILED) {
            auto completed_time_t = std::chrono::system_clock::to_time_t(completed_at);
            struct tm timeinfo2;
            gmtime_s(&timeinfo2, &completed_time_t);
            ss.str("");
            ss << std::put_time(&timeinfo2, "%Y-%m-%dT%H:%M:%SZ");
            j["completed_at"] = ss.str();
        }

        j["log"] = log;
        return j;
    }

    /**
     * @brief Десериализация задачи из JSON
     * @param j JSON-объект с данными задачи
     *
     * Восстанавливает состояние задачи из сохранённого файла.
     */
    virtual void from_json(const nlohmann::json& j) {
        id = j["id"];
        description = j["description"];

        std::string status_str = j["status"];
        if (status_str == "PENDING") status = TaskStatus::PENDING;
        else if (status_str == "COMPLETED") status = TaskStatus::COMPLETED;
        else if (status_str == "FAILED") status = TaskStatus::FAILED;

        log = j["log"].get<std::vector<std::string>>();
    }

    /// @return Идентификатор задачи
    int get_id() const noexcept { return id; }

    /// @return Текущий статус задачи
    TaskStatus get_status() const noexcept { return status; }

    /// @return Строковое представление статуса
    std::string get_status_string() const {
        return status_to_string(status);
    }

    /**
     * @brief Преобразование статуса в строку
     * @param status Статус задачи
     * @return Строка для вывода в консоль и JSON
     */
    static std::string status_to_string(TaskStatus status) {
        switch (status) {
        case TaskStatus::PENDING: return "PENDING";
        case TaskStatus::RUNNING: return "RUNNING";
        case TaskStatus::COMPLETED: return "COMPLETED";
        case TaskStatus::FAILED: return "FAILED";
        default: return "UNKNOWN";
        }
    }

    /**
     * @brief Получить время выполнения в секундах
     * @return Длительность выполнения (0 если не завершена)
     */
    double get_duration_seconds() const {
        if (status != TaskStatus::COMPLETED && status != TaskStatus::FAILED) {
            return 0.0;
        }
        auto duration = completed_at - created_at;
        return std::chrono::duration<double>(duration).count();
    }
};