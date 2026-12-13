#include "quick_sort.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <random>
#include <vector>

namespace {

    using sorting::sort;

    // Сравнивает результат sort() с эталонным std::sort() на той же копии данных.
    template <typename T, typename Compare>
    void ExpectMatchesStdSort(std::vector<T> values, Compare comp) {
        std::vector<T> expected = values;
        std::sort(expected.begin(), expected.end(), comp);
        if (!values.empty()) {
            sort(values.data(), values.data() + values.size(), comp);
        }
        EXPECT_EQ(expected, values);
    }

    // Воспроизводимый генератор случайных чисел.
    std::vector<int> MakeRandomInts(int size, unsigned seed) {
        std::mt19937 rng(seed);
        std::uniform_int_distribution<int> distribution(-1000, 1000);
        std::vector<int> values(size);
        for (int& value : values) {
            value = distribution(rng);
        }
        return values;
    }

    // Пустой диапазон: сортировка не должна обращаться к элементам
    // и не должна менять данные за пределами диапазона.
    TEST(QuickSortTest, EmptyRange) {
        int values[] = { 42 };
        sort(values, values, std::less<int>());
        EXPECT_EQ(42, values[0]);
    }

    // Один элемент уже отсортирован; проверяем, что сортировка
    // не меняет его и корректно обрабатывает граничный размер.
    TEST(QuickSortTest, SingleElement) {
        int values[] = { 7 };
        sort(values, values + 1, std::less<int>());
        EXPECT_EQ(7, values[0]);
    }

    // Массив из двух элементов проверяется в обоих порядках:
    // уже отсортированном и обратном.
    TEST(QuickSortTest, TwoElements) {
        int ascending[] = { 1, 2 };
        sort(ascending, ascending + 2, std::less<int>());
        EXPECT_EQ(1, ascending[0]);
        EXPECT_EQ(2, ascending[1]);

        int descending[] = { 2, 1 };
        sort(descending, descending + 2, std::less<int>());
        EXPECT_EQ(1, descending[0]);
        EXPECT_EQ(2, descending[1]);
    }

    // Уже отсортированный массив: результат должен совпасть
    // с эталонным std::sort, то есть данные остаются на месте.
    TEST(QuickSortTest, AlreadySorted) {
        std::vector<int> values(1000);
        for (int i = 0; i < 1000; ++i) {
            values[i] = i;
        }
        ExpectMatchesStdSort(values, std::less<int>());
    }

    // Обратный порядок — неблагоприятный случай для простого
    // разбиения; проверяем, что median-of-three справляется.
    TEST(QuickSortTest, ReverseSorted) {
        std::vector<int> values(1000);
        for (int i = 0; i < 1000; ++i) {
            values[i] = 1000 - i;
        }
        ExpectMatchesStdSort(values, std::less<int>());
    }

    // Случайные массивы разных размеров, включая пустой и маленькие
    // граничные размеры; результат сравнивается со std::sort.
    TEST(QuickSortTest, RandomArrays) {
        for (int size : { 0, 1, 3, 17, 64, 255, 1000 }) {
            ExpectMatchesStdSort(MakeRandomInts(size, 42u + size), std::less<int>());
        }
    }

    // Отрицательные числа и ноль: проверяем, что сравнение
    // не завязано на неотрицательные значения.
    TEST(QuickSortTest, NegativeNumbers) {
        const std::vector<int> values = { 0, -1, 5, -100, 42, -42, 7, -7 };
        ExpectMatchesStdSort(values, std::less<int>());
    }

    // Много одинаковых значений: проверяем, что разбиение
    // не зацикливается и сохраняет все элементы.
    TEST(QuickSortTest, DuplicateValues) {
        const std::vector<int> values = { 3, 1, 3, 2, 1, 3, 2, 1 };
        ExpectMatchesStdSort(values, std::less<int>());
    }

    // Пользовательский компаратор: сортировка по убыванию должна
    // дать тот же результат, что std::sort с std::greater.
    TEST(QuickSortTest, DescendingComparator) {
        std::vector<int> values = MakeRandomInts(500, 7u);
        std::vector<int> expected = values;
        std::sort(expected.begin(), expected.end(), std::greater<int>());
        sort(values.data(), values.data() + values.size(), std::greater<int>());
        EXPECT_EQ(expected, values);
    }

}  
