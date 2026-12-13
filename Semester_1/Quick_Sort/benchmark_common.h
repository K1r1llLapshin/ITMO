#ifndef QUICK_SORT_BENCHMARK_COMMON_H_
#define QUICK_SORT_BENCHMARK_COMMON_H_

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <numeric>
#include <random>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace benchmark {

    // Таймер высокого разрешения.
    class HighResolutionTimer {
    public:
        HighResolutionTimer() {
#ifdef _WIN32
            LARGE_INTEGER frequency;
            QueryPerformanceFrequency(&frequency);
            frequency_ = frequency.QuadPart;
#else
            frequency_ = 1'000'000'000LL;
#endif
        }

        long long Now() const {
#ifdef _WIN32
            LARGE_INTEGER counter;
            QueryPerformanceCounter(&counter);
            return counter.QuadPart;
#else
            return std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
        }

        double Microseconds(long long start, long long finish) const {
#ifdef _WIN32
            return static_cast<double>(finish - start) * 1'000'000.0
                / static_cast<double>(frequency_);
#else
            return static_cast<double>(finish - start) / 1'000.0;
#endif
        }

    private:
        long long frequency_ = 1;
    };

    inline double Median(std::vector<double> values) {
        if (values.empty()) {
            return 0.0;
        }
        std::sort(values.begin(), values.end());
        const std::size_t middle = values.size() / 2;
        if (values.size() % 2 == 1) {
            return values[middle];
        }
        return 0.5 * (values[middle - 1] + values[middle]);
    }

    // Худший массив для сортировки вставками: строго убывающая
    inline std::vector<int> MakeInsertionWorstCaseArray(int size) {
        std::vector<int> values(static_cast<std::size_t>(size));
        for (int index = 0; index < size; ++index) {
            values[static_cast<std::size_t>(index)] = size - index;
        }
        return values;
    }

    // Типичные распределения входных данных для сравнения сортировок.
    enum class DataType {
        Random,
        Sorted,
        Reverse,
        Duplicates,
    };

    inline const char* DataTypeName(DataType type) {
        switch (type) {
        case DataType::Random:     return "random";
        case DataType::Sorted:     return "sorted";
        case DataType::Reverse:    return "reverse";
        case DataType::Duplicates: return "duplicates";
        }
        return "unknown";
    }

    inline std::vector<int> MakeTypedData(
        DataType type,
        int size,
        unsigned seed) {
        std::vector<int> values(static_cast<std::size_t>(size));

        switch (type) {
        case DataType::Random: {
            std::mt19937 rng(seed);
            std::uniform_int_distribution<int> distribution(0, 1'000'000);
            for (int& value : values) {
                value = distribution(rng);
            }
            break;
        }
        case DataType::Sorted:
            std::iota(values.begin(), values.end(), 0);
            break;
        case DataType::Reverse:
            for (int index = 0; index < size; ++index) {
                values[static_cast<std::size_t>(index)] = size - 1 - index;
            }
            break;
        case DataType::Duplicates: {
            std::mt19937 rng(seed);
            std::uniform_int_distribution<int> distribution(0, 9);
            for (int& value : values) {
                value = distribution(rng);
            }
            break;
        }
        }

        return values;
    }

    // Число копий для одного замера. На маленьких массивах нужно много
    // копий, чтобы таймер не шумел
    inline int CopiesForSize(int size) {
        if (size <= 100) {
            return 5'001;
        }
        if (size <= 500) {
            return 1'001;
        }
        if (size <= 1'000) {
            return 501;
        }
        if (size <= 10'000) {
            return 51;
        }
        if (size <= 100'000) {
            return 3;
        }
        return 1;
    }

}

#endif
