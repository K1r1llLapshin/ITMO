#ifndef SORTING_QUICK_SORT_H_
#define SORTING_QUICK_SORT_H_

#include <utility>

namespace sorting {

    inline constexpr int kInsertionSortThreshold = 16;

    template <typename T, typename Compare>
    void sort(T* first, T* last, Compare comp);


    namespace internal {

        template <typename T>
        void Swap(T* a, T* b) {
            if (a == b) {
                return; 
            }
            T temporary(std::move(*a));
            *a = std::move(*b);
            *b = std::move(temporary);
        }

        template <typename T, typename Compare>
        T* MedianOfThree(T* a, T* b, T* c, Compare comp) {
            if (comp(*b, *a)) {
                Swap(a, b);
            }
            if (comp(*c, *b)) {
                Swap(b, c);
                if (comp(*b, *a)) { 
                    Swap(a, b);
                }
            }
            return b;
        }

        template <typename T, typename Compare>
        void InsertionSort(T* first, T* last, Compare comp) {
            for (T* current = first + 1; current < last; ++current) {
                T value(std::move(*current));  
                T* hole = current;
                while (hole > first && comp(value, *(hole - 1))) {
                    *hole = std::move(*(hole - 1));  
                    --hole;
                }
                *hole = std::move(value); 
            }
        }

        template <typename T, typename Compare>
        T* Partition(T* first, T* last, Compare comp) {
            T* const middle = first + (last - first) / 2;

            Swap(first, MedianOfThree(first, middle, last - 1, comp));

            T* left = first + 1;
            T* right = last - 1;
            while (true) {
                // Ищем слева элемент, который должен стоять после опорного.
                while (left <= right && comp(*left, *first)) {
                    ++left;
                }
                // Ищем справа элемент, который должен стоять до опорного.
                while (left <= right && comp(*first, *right)) {
                    --right;
                }
                if (left > right) {
                    break;  // указатели встретились — разбиение готово
                }
                Swap(left, right);
                ++left;
                --right;
            }

            Swap(first, right);
            return right;
        }

        // Чистая быстрая сортировка
        template <typename T, typename Compare>
        void QuickSortPure(T* first, T* last, Compare comp) {
            while (last - first > 1) {
                T* const pivot = Partition(first, last, comp);

                if (pivot - first < last - pivot - 1) {
                    QuickSortPure(first, pivot, comp);
                    first = pivot + 1;
                }
                else {
                    QuickSortPure(pivot + 1, last, comp);
                    last = pivot;
                }
            }
        }

        template <typename T, typename Compare>
        void QuickSortImpl(T* first, T* last, Compare comp, int threshold) {
            while (last - first > 1) {
                if (last - first <= threshold) {
                    InsertionSort(first, last, comp);
                    return;
                }

                T* const pivot = Partition(first, last, comp);

                if (pivot - first < last - pivot - 1) {
                    QuickSortImpl(first, pivot, comp, threshold);
                    first = pivot + 1;
                }
                else {
                    QuickSortImpl(pivot + 1, last, comp, threshold);
                    last = pivot;
                }
            }
        }

    }

    template <typename T, typename Compare>
    void sort(T* first, T* last, Compare comp, int threshold) {
        if (first == nullptr || last == nullptr || last - first < 2) {
            return;
        }
        if (threshold < 2) {
            threshold = 2;
        }
        internal::QuickSortImpl(first, last, comp, threshold);
    }

    template <typename T, typename Compare>
    void sort(T* first, T* last, Compare comp) {
        sort(first, last, comp, kInsertionSortThreshold);
    }


}

#endif
