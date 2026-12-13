#include "Quick_Sort/quick_sort.h"
#include "benchmark_common.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {

    using benchmark::HighResolutionTimer;
    using benchmark::MakeInsertionWorstCaseArray;
    using benchmark::Median;

    constexpr int kMinArraySize = 4;
    constexpr int kMaxArraySize = 64;
    constexpr int kRepeats = 9;
    constexpr int kCopiesPerMeasurement = 1000;

    volatile long long sink = 0;

    // Замер пачки одинаковых массивов. Время делится на число копий,
    // поэтому получается среднее время одной сортировки.
    template <typename SortFunction>
    double MeasureBatchMicroseconds(
        const std::vector<int>& source,
        SortFunction sort_function,
        int copies_count,
        const HighResolutionTimer& timer) {
        const std::size_t size = source.size();
        if (size < 2 || copies_count <= 0) {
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

        // Проверяем первую копию после замера, чтобы проверка
        // не попадала в измеряемое время.
        if (!std::is_sorted(
            copies.begin(),
            copies.begin() + static_cast<std::ptrdiff_t>(size))) {
            std::cerr << "Ошибка сортировки, n = " << size << '\n';
            std::exit(1);
        }

        return timer.Microseconds(start, finish)
            / static_cast<double>(copies_count);
    }

}  // namespace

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

    HighResolutionTimer timer;

    const auto pure_quicksort = [](int* first, int* last) {
        sorting::internal::QuickSortPure(
            first, last, std::less<int>());
    };
    const auto insertion_sort = [](int* first, int* last) {
        sorting::internal::InsertionSort(
            first, last, std::less<int>());
    };

    // Прогрев не входит в результаты.
    {
        const std::vector<int> warmup_source =
            MakeInsertionWorstCaseArray(kMaxArraySize);
        MeasureBatchMicroseconds(
            warmup_source, pure_quicksort, 100, timer);
        MeasureBatchMicroseconds(
            warmup_source, insertion_sort, 100, timer);
    }

    std::ofstream out(output_dir / "benchmark.csv");
    if (!out) {
        std::cerr << "Не удалось создать results/benchmark.csv\n";
        return 1;
    }

    out << "n,quicksort_us,insertion_us,difference_us\n";

    std::cout << "Поиск порога QuickSort\n"
        << "Массив: строго убывающий (худший случай для InsertionSort)\n"
        << "Размер массива n = " << kMinArraySize
        << ".." << kMaxArraySize
        << ", копий на замер = " << kCopiesPerMeasurement
        << ", повторов = " << kRepeats
        << ", медиана; таймер QueryPerformanceCounter\n"
        << "QuickSort — чистая, без InsertionSort\n\n";
    std::cout << "n\tQuickSort, мкс\tInsertionSort, мкс\tРазница, мкс\n";

    int best_threshold = kMinArraySize;
    bool found_insertion_better = false;

    for (int size = kMinArraySize; size <= kMaxArraySize; ++size) {
        const std::vector<int> source =
            MakeInsertionWorstCaseArray(size);

        std::vector<double> quicksort_runs;
        std::vector<double> insertion_runs;
        quicksort_runs.reserve(kRepeats);
        insertion_runs.reserve(kRepeats);

        for (int repeat = 0; repeat < kRepeats; ++repeat) {
            quicksort_runs.push_back(MeasureBatchMicroseconds(
                source,
                pure_quicksort,
                kCopiesPerMeasurement,
                timer));
            insertion_runs.push_back(MeasureBatchMicroseconds(
                source,
                insertion_sort,
                kCopiesPerMeasurement,
                timer));
        }

        const double quicksort_us = Median(quicksort_runs);
        const double insertion_us = Median(insertion_runs);
        const double difference_us = insertion_us - quicksort_us;

        out << size << ',' << std::fixed << std::setprecision(6)
            << quicksort_us << ',' << insertion_us << ','
            << difference_us << '\n';

        std::cout << size << '\t'
            << std::fixed << std::setprecision(3) << quicksort_us << '\t'
            << insertion_us << '\t'
            << difference_us << '\n';

        // Порог — последний размер, на котором InsertionSort
        // не медленнее чистой QuickSort.
        if (insertion_us <= quicksort_us) {
            best_threshold = size;
            found_insertion_better = true;
        }
    }

    std::cout << '\n';
    if (!found_insertion_better) {
        std::cout << "InsertionSort не оказался быстрее даже на n = "
            << kMinArraySize << "; выбран минимальный размер "
            << kMinArraySize << '\n';
    }
    else if (best_threshold == kMaxArraySize) {
        std::cout << "InsertionSort быстрее на всём диапазоне; "
            << "порог ограничен n = " << kMaxArraySize << '\n';
    }

    std::cout << "Выбранный порог: " << best_threshold << '\n';

    std::ofstream threshold_out(output_dir / "threshold.txt");
    if (!threshold_out) {
        std::cerr << "Не удалось создать results/threshold.txt\n";
        return 1;
    }
    threshold_out << best_threshold << '\n';

    return 0;
}
