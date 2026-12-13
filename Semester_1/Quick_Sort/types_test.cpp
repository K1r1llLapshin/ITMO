#include "Quick_Sort/quick_sort.h"
#include "benchmark_common.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

    using benchmark::CopiesForSize;
    using benchmark::DataType;
    using benchmark::DataTypeName;
    using benchmark::HighResolutionTimer;
    using benchmark::MakeTypedData;
    using benchmark::Median;

    // Число разных наборов данных для одного типа и размера.
    constexpr int kSeedCount = 5;

    volatile long long sink = 0;

    // Среднее время одной сортировки в микросекундах.
    // Сортируем пачку одинаковых копий, чтобы уменьшить вклад таймера,
    // затем делим суммарное время на число копий.
    template <typename SortFunction>
    double MeasureAverageMicroseconds(
        const std::vector<int>& source,
        SortFunction sort_function,
        int copies_count,
        const HighResolutionTimer& timer) {
        const std::size_t size = source.size();
        if (size < 2) {
            return 0.0;
        }

        std::vector<int> copies(
            static_cast<std::size_t>(copies_count) * size);
        for (int copy = 0; copy < copies_count; ++copy) {
            std::copy(
                source.begin(),
                source.end(),
                copies.begin() + static_cast<std::size_t>(copy) * size);
        }

        const long long start = timer.Now();
        for (int copy = 0; copy < copies_count; ++copy) {
            int* first =
                copies.data() + static_cast<std::size_t>(copy) * size;
            sort_function(first, first + size);
        }
        const long long finish = timer.Now();

        for (int copy = 0; copy < copies_count; ++copy) {
            sink = sink + copies[
                static_cast<std::size_t>(copy) * size + size / 2];
        }

        return timer.Microseconds(start, finish) / copies_count;
    }

    // Проверяет, что сортировщик действительно упорядочивает данные
    template <typename SortFunction>
    bool IsSortedAfter(
        const std::vector<int>& source,
        SortFunction sort_function) {
        std::vector<int> check = source;
        if (check.size() > 1) {
            sort_function(check.data(), check.data() + check.size());
        }
        return std::is_sorted(check.begin(), check.end());
    }

}

int main() {
#ifdef _WIN32
    // Одно производительное ядро и повышенный приоритет уменьшают
    // разброс замеров от планировщика.
    SetThreadAffinityMask(GetCurrentThread(), 1 << 2);
    SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
#endif

    const std::filesystem::path output_dir = "results";
    std::error_code error;
    std::filesystem::create_directories(output_dir, error);
    if (error) {
        std::cerr << "Не удалось создать папку results: "
            << error.message() << '\n';
        return 1;
    }

    const int threshold = sorting::kInsertionSortThreshold;
    HighResolutionTimer timer;

    // Наборы входных данных
    const std::vector<DataType> data_types = {
        DataType::Random,
        DataType::Sorted,
        DataType::Reverse,
        DataType::Duplicates,
    };

    // Размеры выбраны по логарифмической сетке от 1 до 1'000'000.
    const std::vector<int> type_sizes = {
        1, 2, 5, 10, 20, 50, 100, 200, 500,
        1'000, 2'000, 5'000, 10'000, 20'000, 50'000,
        100'000, 200'000, 500'000, 1'000'000,
    };

    std::ofstream out(output_dir / "benchmark_types.csv");
    if (!out) {
        std::cerr << "Не удалось создать results/benchmark_types.csv\n";
        return 1;
    }

    out << "n,"
        << "random_custom_us,random_std_us,"
        << "sorted_custom_us,sorted_std_us,"
        << "reverse_custom_us,reverse_std_us,"
        << "duplicates_custom_us,duplicates_std_us\n";

    std::cout << "Сравнение типов входных данных и std::sort\n"
        << "Порог QuickSort = " << threshold
        << " (results/threshold.txt)\n"
        << "Размеры n = 1..1'000'000, медиана "
        << kSeedCount << " наборов данных\n\n";

    std::cout << std::right << std::setw(8) << "n";
    for (DataType type : data_types) {
        const std::string name = DataTypeName(type);
        std::cout << std::setw(16) << (name + "_my")
            << std::setw(16) << (name + "_std");
    }
    std::cout << '\n';
    std::cout << std::fixed << std::setprecision(3);

    for (int size : type_sizes) {
        const int copies_count = CopiesForSize(size);
        std::vector<double> custom_times(data_types.size(), 0.0);
        std::vector<double> std_times(data_types.size(), 0.0);

        for (std::size_t type_index = 0;
            type_index < data_types.size();
            ++type_index) {
            const DataType type = data_types[type_index];
            std::vector<double> custom_runs;
            std::vector<double> std_runs;
            custom_runs.reserve(kSeedCount);
            std_runs.reserve(kSeedCount);

            const auto custom_sort =
                [threshold](int* first, int* last) {
                sorting::sort(
                    first, last, std::less<int>(), threshold);
                };
            const auto std_sort = [](int* first, int* last) {
                std::sort(first, last, std::less<int>());
                };

            for (int seed = 0; seed < kSeedCount; ++seed) {
                const unsigned data_seed =
                    30'000u
                    + static_cast<unsigned>(type_index) * 1'000u
                    + static_cast<unsigned>(seed);
                const std::vector<int> source =
                    MakeTypedData(type, size, data_seed);

                // Проверяем корректность один раз на тип и размер.
                if (seed == 0) {
                    if (!IsSortedAfter(source, custom_sort)) {
                        std::cerr << "Ошибка моей сортировки на данных "
                            << DataTypeName(type)
                            << " при n = " << size << '\n';
                        return 1;
                    }
                    if (!IsSortedAfter(source, std_sort)) {
                        std::cerr << "Ошибка std::sort на данных "
                            << DataTypeName(type)
                            << " при n = " << size << '\n';
                        return 1;
                    }
                }

                custom_runs.push_back(MeasureAverageMicroseconds(
                    source,
                    custom_sort,
                    copies_count,
                    timer));
                std_runs.push_back(MeasureAverageMicroseconds(
                    source,
                    std_sort,
                    copies_count,
                    timer));
            }

            custom_times[type_index] = Median(custom_runs);
            std_times[type_index] = Median(std_runs);
        }

        out << size << std::fixed << std::setprecision(3);
        std::cout << std::setw(8) << size;
        for (std::size_t type_index = 0;
            type_index < data_types.size();
            ++type_index) {
            out << ',' << custom_times[type_index]
                << ',' << std_times[type_index];
            std::cout << std::setw(16) << custom_times[type_index]
                << std::setw(16) << std_times[type_index];
        }
        out << '\n';
        std::cout << '\n';
    }

    std::cout << "\nГотово: results/benchmark_types.csv\n";
    return 0;
}
