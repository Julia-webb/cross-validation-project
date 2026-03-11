/**
 * @file ClassificationTask.h
 * @brief Класс для кросс-валидации классификатора (Вариант 1)
 * @author Дурягина Юлия
 * @date 2026
 *
 * Реализует k-fold кросс-валидацию для задачи классификации.
 * Содержит простой классификатор на основе ближайшего соседа.
 * Вычисляет метрики: accuracy, precision, recall, F1-score.
 */

#pragma once

#include "Task.h"
#include "Dataset.h"
#include <cmath>
#include <random>
#include <numeric>
#include <iomanip>
#include <limits>

 /**
  * @struct ClassificationMetrics
  * @brief Структура для хранения метрик классификации
  *
  * Содержит все вычисляемые метрики и матрицу ошибок.
  */
struct ClassificationMetrics {
    double accuracy = 0.0;      ///< Доля правильных ответов
    double precision = 0.0;      ///< Точность положительных предсказаний
    double recall = 0.0;         ///< Полнота (доля найденных объектов)
    double f1_score = 0.0;       ///< Гармоническое среднее precision и recall
    std::vector<std::vector<int>> confusion_matrix;  ///< Матрица ошибок

    /**
     * @brief Сериализация метрик в JSON
     * @return JSON-объект с метриками
     */
    nlohmann::json to_json() const {
        nlohmann::json j;
        j["accuracy"] = accuracy;
        j["precision"] = precision;
        j["recall"] = recall;
        j["f1"] = f1_score;
        j["confusion_matrix"] = confusion_matrix;
        return j;
    }

    /**
     * @brief Загрузка метрик из JSON
     * @param j JSON-объект с метриками
     */
    void from_json(const nlohmann::json& j) {
        if (j.contains("accuracy")) accuracy = j["accuracy"];
        if (j.contains("precision")) precision = j["precision"];
        if (j.contains("recall")) recall = j["recall"];
        if (j.contains("f1")) f1_score = j["f1"];
        if (j.contains("confusion_matrix")) {
            confusion_matrix = j["confusion_matrix"].get<std::vector<std::vector<int>>>();
        }
    }
};

/**
 * @class SimpleClassifier
 * @brief Простейший классификатор на основе ближайшего соседа
 *
 * Для предсказания использует евклидово расстояние до точек обучения.
 * Выбирает класс самой близкой точки из обучающей выборки.
 */
class SimpleClassifier {
private:
    std::vector<DataPoint> training_data;  ///< Обучающая выборка

public:
    void train(const Dataset& data) {
        training_data = data.get_points();
    }

    /**
     * @brief Предсказание класса для одной точки
     * @param point Точка данных
     * @return Предсказанный класс
     *
     * Алгоритм: поиск ближайшего соседа по евклидову расстоянию.
     */
    int predict(const DataPoint& point) const {
        if (training_data.empty()) return 0;

        int best_class = training_data[0].true_class;
        double min_distance = std::numeric_limits<double>::max();

        for (const auto& train_point : training_data) {
            double dist = 0.0;
            size_t num_features = std::min(point.features.size(), train_point.features.size());

            for (size_t i = 0; i < num_features; ++i) {
                double diff = point.features[i] - train_point.features[i];
                dist += diff * diff;
            }
            dist = std::sqrt(dist);

            if (dist < min_distance) {
                min_distance = dist;
                best_class = train_point.true_class;
            }
        }

        return best_class;
    }

    /**
     * @brief Пакетное предсказание для нескольких точек
     * @param test_points Вектор тестовых точек
     * @return Вектор предсказанных классов
     */
    std::vector<int> predict_batch(const std::vector<DataPoint>& test_points) const {
        std::vector<int> predictions;
        for (const auto& point : test_points) {
            predictions.push_back(predict(point));
        }
        return predictions;
    }
};

/**
 * @class ClassificationTask
 * @brief Задача кросс-валидации классификатора
 *
 * Наследуется от Task и реализует метод execute().
 * Выполняет k-fold кросс-валидацию и вычисляет метрики.
 */
class ClassificationTask : public Task {
private:
    Dataset dataset;                          ///< Датасет с данными
    int k_folds;                               ///< Количество блоков
    std::string dataset_source;                 ///< Исходные данные (для JSON)
    std::vector<ClassificationMetrics> fold_metrics;  ///< Метрики по блокам
    ClassificationMetrics avg_metrics;          ///< Средние метрики
    ClassificationMetrics stddev_metrics;       ///< Стандартные отклонения

public:
    /**
     * @brief Конструктор задачи
     * @param id Идентификатор
     * @param desc Описание
     * @param k Количество блоков
     * @param csv_data Данные в формате CSV
     *
     * Загружает датасет и проверяет его корректность.
     */
    ClassificationTask(int id, const std::string& desc, int k, const std::string& csv_data)
        : Task(id, desc), k_folds(k), dataset_source(csv_data) {

        if (!dataset.load_from_csv(csv_data)) {
            throw std::runtime_error("Failed to load dataset");
        }

        log.push_back("Loaded " + std::to_string(dataset.size()) + " points");
        log.push_back("Features: " + std::to_string(dataset.num_features()));
        log.push_back("Folds: " + std::to_string(k_folds));
    }

    /**
     * @brief Конструктор из JSON
     * @param j JSON-объект с данными задачи
     */
    ClassificationTask(const nlohmann::json& j) : Task(0, "") {
        from_json(j);
    }

    /**
     * @brief Выполнение кросс-валидации
     *
     * Основной метод, реализующий алгоритм:
     * 1. Проверка параметров
     * 2. Перемешивание данных
     * 3. Для каждого блока:
     *    - Разбиение на train/test
     *    - Обучение классификатора
     *    - Предсказание
     *    - Вычисление метрик
     * 4. Усреднение результатов
     */
    void execute() override {
        try {
            status = TaskStatus::RUNNING;
            log.push_back("Start cross-validation");

            if (k_folds < 2 || k_folds > 10) {
                throw std::runtime_error("k_folds must be between 2 and 10");
            }

            if (dataset.size() < static_cast<size_t>(k_folds)) {
                throw std::runtime_error("Dataset too small");
            }

            dataset.shuffle();
            fold_metrics.clear();

            for (int fold = 0; fold < k_folds; ++fold) {
                log.push_back("Fold " + std::to_string(fold + 1));

                auto [train_data, test_data] = dataset.get_fold(fold, k_folds);

                SimpleClassifier classifier;
                classifier.train(train_data);

                std::vector<int> predictions = classifier.predict_batch(test_data.get_points());

                std::vector<int> true_classes;
                for (const auto& point : test_data.get_points()) {
                    true_classes.push_back(point.true_class);
                }

                ClassificationMetrics metrics = compute_metrics(predictions, true_classes);
                fold_metrics.push_back(metrics);
            }

            compute_average_metrics();

            completed_at = std::chrono::system_clock::now();
            status = TaskStatus::COMPLETED;
            log.push_back("Cross-validation completed");
        }
        catch (const std::exception& e) {
            status = TaskStatus::FAILED;
            log.push_back("Error: " + std::string(e.what()));
            throw;
        }
    }

    /**
     * @brief Сериализация задачи в JSON
     * @return JSON-объект с параметрами и результатами
     */
    nlohmann::json to_json() const override {
        nlohmann::json j = Task::to_json();
        j["type"] = "ClassificationTask";
        j["params"]["k_folds"] = k_folds;
        j["params"]["dataset"] = dataset_source;

        if (!fold_metrics.empty()) {
            j["results"]["fold_metrics"] = nlohmann::json::array();
            for (size_t i = 0; i < fold_metrics.size(); ++i) {
                j["results"]["fold_metrics"].push_back(fold_metrics[i].to_json());
            }
            j["results"]["avg_metrics"] = avg_metrics.to_json();

            nlohmann::json stddev_json;
            stddev_json["accuracy"] = stddev_metrics.accuracy;
            stddev_json["precision"] = stddev_metrics.precision;
            stddev_json["recall"] = stddev_metrics.recall;
            stddev_json["f1"] = stddev_metrics.f1_score;
            j["results"]["stddev"] = stddev_json;
        }

        return j;
    }

    /**
     * @brief Загрузка задачи из JSON
     * @param j JSON-объект с данными задачи
     */
    void from_json(const nlohmann::json& j) override {
        Task::from_json(j);

        k_folds = j["params"].value("k_folds", 5);
        dataset_source = j["params"].value("dataset", "");

        if (!dataset_source.empty()) {
            dataset.load_from_csv(dataset_source);
        }

        if (j.contains("results") && j["results"].contains("fold_metrics")) {
            fold_metrics.clear();
            for (const auto& m_json : j["results"]["fold_metrics"]) {
                ClassificationMetrics m;
                m.from_json(m_json);
                fold_metrics.push_back(m);
            }

            if (j["results"].contains("avg_metrics")) {
                avg_metrics.from_json(j["results"]["avg_metrics"]);
            }

            if (j["results"].contains("stddev")) {
                auto stddev_json = j["results"]["stddev"];
                stddev_metrics.accuracy = stddev_json.value("accuracy", 0.0);
                stddev_metrics.precision = stddev_json.value("precision", 0.0);
                stddev_metrics.recall = stddev_json.value("recall", 0.0);
                stddev_metrics.f1_score = stddev_json.value("f1", 0.0);
            }
        }

        if (j.contains("log")) {
            log = j["log"].get<std::vector<std::string>>();
        }
    }

    /**
     * @brief Вывод результатов в консоль
     *
     * Форматированный вывод всех метрик и матрицы ошибок.
     */
    void print_results() const {
        std::cout << "\n========== РЕЗУЛЬТАТЫ КРОСС-ВАЛИДАЦИИ ==========\n";
        std::cout << "Блоков: " << k_folds << "\n";
        std::cout << "Точек: " << dataset.size() << "\n";

        auto classes = dataset.get_unique_classes();
        std::cout << "Классов: " << classes.size() << "\n";

        if (!fold_metrics.empty()) {
            std::cout << "\n--- Метрики по блокам ---\n";
            std::cout << std::left;
            std::cout << std::setw(6) << "Блок"
                << std::setw(12) << "Accuracy"
                << std::setw(12) << "Precision"
                << std::setw(12) << "Recall"
                << "F1\n";
            std::cout << "\n------------------------------------------------------------\n";

            for (size_t i = 0; i < fold_metrics.size(); ++i) {
                std::cout << std::left
                    << std::setw(6) << (i + 1)
                    << std::setw(12) << std::fixed << std::setprecision(4) << fold_metrics[i].accuracy
                    << std::setw(12) << fold_metrics[i].precision
                    << std::setw(12) << fold_metrics[i].recall
                    << fold_metrics[i].f1_score << "\n";
            }

            std::cout << "\n--- Средние метрики (mean ± std) ---\n";
            std::cout << "Accuracy:  " << avg_metrics.accuracy << " ± " << stddev_metrics.accuracy << "\n";
            std::cout << "Precision: " << avg_metrics.precision << " ± " << stddev_metrics.precision << "\n";
            std::cout << "Recall:    " << avg_metrics.recall << " ± " << stddev_metrics.recall << "\n";
            std::cout << "F1-score:  " << avg_metrics.f1_score << " ± " << stddev_metrics.f1_score << "\n";

            // Вывод матрицы ошибок для последнего блока
            const auto& last_cm = fold_metrics.back().confusion_matrix;
            if (!last_cm.empty()) {
                std::cout << "\n--- Матрица ошибок (последний блок) ---\n";

                // Заголовок
                std::cout << "     ";
                for (int c : classes) {
                    std::cout << "  " << c << " ";
                }
                std::cout << "\n";

                // Строки матрицы
                for (size_t i = 0; i < last_cm.size(); ++i) {
                    std::cout << "  " << classes[i] << "  ";
                    for (size_t j = 0; j < last_cm[i].size(); ++j) {
                        std::cout << std::setw(3) << last_cm[i][j] << " ";
                    }
                    std::cout << "\n";
                }
            }
        }

        std::cout << "================================================\n";
    }

private:
    /**
     * @brief Вычисление метрик классификации
     * @param predictions Вектор предсказанных классов
     * @param true_classes Вектор истинных классов
     * @return Структура с метриками
     *
     * Вычисляет:
     * - Accuracy (точность)
     * - Precision (точность положительных предсказаний)
     * - Recall (полнота)
     * - F1-score (гармоническое среднее)
     * - Матрицу ошибок
     */
    ClassificationMetrics compute_metrics(const std::vector<int>& predictions,
        const std::vector<int>& true_classes) {
        ClassificationMetrics metrics;

        if (predictions.empty() || true_classes.empty() || predictions.size() != true_classes.size()) {
            return metrics;
        }

        // Вычисляем accuracy
        int correct = 0;
        for (size_t i = 0; i < predictions.size(); ++i) {
            if (predictions[i] == true_classes[i]) {
                correct++;
            }
        }
        metrics.accuracy = static_cast<double>(correct) / predictions.size();

        // Получаем уникальные классы
        std::vector<int> classes = dataset.get_unique_classes();
        int num_classes = static_cast<int>(classes.size());

        // Создаём матрицу ошибок
        metrics.confusion_matrix.resize(num_classes, std::vector<int>(num_classes, 0));

        // Заполняем матрицу ошибок
        for (size_t i = 0; i < predictions.size(); ++i) {
            int pred = predictions[i];
            int true_c = true_classes[i];

            int pred_idx = -1, true_idx = -1;
            for (int j = 0; j < num_classes; ++j) {
                if (classes[j] == pred) pred_idx = j;
                if (classes[j] == true_c) true_idx = j;
            }

            if (pred_idx >= 0 && true_idx >= 0) {
                metrics.confusion_matrix[true_idx][pred_idx]++;
            }
        }

        // Вычисляем precision и recall для каждого класса (macro-averaging)
        double precision_sum = 0.0;
        double recall_sum = 0.0;
        int valid_classes = 0;

        for (int c = 0; c < num_classes; ++c) {
            int tp = metrics.confusion_matrix[c][c];
            int fp = 0, fn = 0;

            // Считаем FP и FN для класса c
            for (int i = 0; i < num_classes; ++i) {
                if (i != c) {
                    fp += metrics.confusion_matrix[i][c];  // Колонка c (кроме диагонали)
                    fn += metrics.confusion_matrix[c][i];  // Строка c (кроме диагонали)
                }
            }

            double class_precision = (tp + fp > 0) ? static_cast<double>(tp) / (tp + fp) : 0.0;
            double class_recall = (tp + fn > 0) ? static_cast<double>(tp) / (tp + fn) : 0.0;

            precision_sum += class_precision;
            recall_sum += class_recall;
            valid_classes++;
        }

        // Усредняем метрики
        if (valid_classes > 0) {
            metrics.precision = precision_sum / valid_classes;
            metrics.recall = recall_sum / valid_classes;

            if (metrics.precision + metrics.recall > 0) {
                metrics.f1_score = 2 * metrics.precision * metrics.recall /
                    (metrics.precision + metrics.recall);
            }
        }

        return metrics;
    }

    /**
     * @brief Вычисление средних метрик и стандартных отклонений
     *
     * Усредняет метрики по всем блокам и вычисляет стандартное отклонение.
     */
    void compute_average_metrics() {
        if (fold_metrics.empty()) return;

        size_t n = fold_metrics.size();

        double sum_acc = 0.0, sum_prec = 0.0, sum_rec = 0.0, sum_f1 = 0.0;

        for (size_t i = 0; i < n; ++i) {
            sum_acc += fold_metrics[i].accuracy;
            sum_prec += fold_metrics[i].precision;
            sum_rec += fold_metrics[i].recall;
            sum_f1 += fold_metrics[i].f1_score;
        }

        avg_metrics.accuracy = sum_acc / n;
        avg_metrics.precision = sum_prec / n;
        avg_metrics.recall = sum_rec / n;
        avg_metrics.f1_score = sum_f1 / n;

        double var_acc = 0.0, var_prec = 0.0, var_rec = 0.0, var_f1 = 0.0;

        for (size_t i = 0; i < n; ++i) {
            var_acc += std::pow(fold_metrics[i].accuracy - avg_metrics.accuracy, 2);
            var_prec += std::pow(fold_metrics[i].precision - avg_metrics.precision, 2);
            var_rec += std::pow(fold_metrics[i].recall - avg_metrics.recall, 2);
            var_f1 += std::pow(fold_metrics[i].f1_score - avg_metrics.f1_score, 2);
        }

        stddev_metrics.accuracy = std::sqrt(var_acc / n);
        stddev_metrics.precision = std::sqrt(var_prec / n);
        stddev_metrics.recall = std::sqrt(var_rec / n);
        stddev_metrics.f1_score = std::sqrt(var_f1 / n);
    }
};