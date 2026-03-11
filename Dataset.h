/**
 * @file Dataset.h
 * @brief Класс для представления и работы с датасетом
 * @author Дурягина Юлия
 * @date 2026
 *
 * Предоставляет функциональность для хранения и обработки данных:
 * - Загрузка из CSV-строки
 * - Перемешивание данных
 * - Разбиение на блоки для кросс-валидации
 */

#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <random>
#include <cmath>
#include <map>

 /**
  * @struct DataPoint
  * @brief Структура для хранения одной точки данных
  *
  * Содержит вектор признаков и метку класса.
  */
struct DataPoint {
    std::vector<double> features;  ///< Признаки точки (числовые)
    int true_class;                 ///< Истинный класс (0, 1, 2...)

    DataPoint() : true_class(0) {}

    DataPoint(const std::vector<double>& f, int c) : features(f), true_class(c) {}
};

/**
 * @class Dataset
 * @brief Класс для работы с набором данных
 *
 * Позволяет загружать данные из CSV-формата,
 * перемешивать их и разбивать на блоки для кросс-валидации.
 */
class Dataset {
private:
    std::vector<DataPoint> data;  ///< Вектор точек данных

public:
    Dataset() = default;

    /**
     * @brief Загрузка данных из CSV-строки
     * @param csv_data Строка в формате CSV (признаки через запятую, последний - класс)
     * @return true если загрузка успешна
     *
     * Пример строки: "5.1,3.5,1.4,0.2,0"
     */
    bool load_from_csv(const std::string& csv_data) {
        data.clear();
        std::istringstream stream(csv_data);
        std::string line;

        while (std::getline(stream, line)) {
            if (line.empty()) continue;

            std::istringstream line_stream(line);
            std::string cell;
            std::vector<double> features;

            while (std::getline(line_stream, cell, ',')) {
                try {
                    features.push_back(std::stod(cell));
                }
                catch (...) {
                    // Пропускаем нечисловые значения
                }
            }

            if (features.size() >= 2) {
                int class_label = static_cast<int>(features.back());
                features.pop_back();  // Удаляем класс из признаков
                data.emplace_back(features, class_label);
            }
        }

        return !data.empty();
    }

    /**
     * @brief Перемешивание данных в случайном порядке
     *
     * Использует mt19937 для качественного перемешивания.
     */
    void shuffle() {
        static std::random_device rd;
        static std::mt19937 g(rd());
        std::shuffle(data.begin(), data.end(), g);
    }

    /// @return Количество точек в датасете
    size_t size() const { return data.size(); }

    /// @return Количество признаков (размерность пространства)
    size_t num_features() const {
        if (data.empty()) return 0;
        return data[0].features.size();
    }

    /**
     * @brief Получить список уникальных классов
     * @return Вектор с номерами классов (отсортированный)
     */
    std::vector<int> get_unique_classes() const {
        std::vector<int> classes;
        for (const auto& point : data) {
            if (std::find(classes.begin(), classes.end(), point.true_class) == classes.end()) {
                classes.push_back(point.true_class);
            }
        }
        std::sort(classes.begin(), classes.end());
        return classes;
    }

    /**
     * @brief Разбиение на обучающую и тестовую выборки для одного блока
     * @param fold_idx Номер блока (0..total_folds-1)
     * @param total_folds Общее количество блоков
     * @return Пара (обучающая выборка, тестовая выборка)
     *
     * Реализует стандартное k-fold разбиение:
     * - Один блок становится тестовым
     * - Остальные блоки становятся обучающими
     */
    std::pair<Dataset, Dataset> get_fold(int fold_idx, int total_folds) const {
        Dataset train, test;

        size_t total_size = data.size();
        size_t fold_size = total_size / total_folds;
        size_t remainder = total_size % total_folds;

        // Вычисляем начало текущего блока
        size_t start = 0;
        for (int i = 0; i < fold_idx; ++i) {
            start += fold_size + (i < static_cast<int>(remainder) ? 1 : 0);
        }

        size_t current_fold_size = fold_size + (fold_idx < static_cast<int>(remainder) ? 1 : 0);
        size_t end = start + current_fold_size;

        // Распределяем точки
        for (size_t i = 0; i < total_size; ++i) {
            if (i >= start && i < end) {
                test.data.push_back(data[i]);  // Текущий блок - тестовый
            }
            else {
                train.data.push_back(data[i]);  // Остальные - обучающие
            }
        }

        return { train, test };
    }

    /// @return Константная ссылка на все точки данных
    const std::vector<DataPoint>& get_points() const { return data; }
};