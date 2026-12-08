// Модульные тесты для containers::Array (Google Test).

#include "dynamic_array.h"
#include <gtest/gtest.h>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

    using dynamic_array::Array;

    // Вспомогательный тип, считающий живые объекты: позволяет поймать утечки,
    // пропущенные конструкторы и двойные деструкторы.
    class Tracked {
    public:
        Tracked() { ++live_count; }
        explicit Tracked(int value) : value_(value) { ++live_count; }
        Tracked(const Tracked& other) : value_(other.value_) { ++live_count; }
        Tracked(Tracked&& other) noexcept : value_(other.value_) { ++live_count; }
        Tracked& operator=(const Tracked& other) = default;
        Tracked& operator=(Tracked&& other) noexcept = default;
        ~Tracked() { --live_count; }

        int value() const { return value_; }

        static inline int live_count = 0;

    private:
        int value_ = 0;
    };

    // Тип без операторов присваивания: сдвиг должен работать через конструкторы.
    class CopyConstructibleNoAssign {
    public:
        explicit CopyConstructibleNoAssign(int value) : value_(value) {}
        CopyConstructibleNoAssign(const CopyConstructibleNoAssign& other)
            : value_(other.value_) {}
        CopyConstructibleNoAssign(CopyConstructibleNoAssign&& other) noexcept
            : value_(other.value_) {}
        CopyConstructibleNoAssign& operator=(const CopyConstructibleNoAssign&) = delete;
        CopyConstructibleNoAssign& operator=(CopyConstructibleNoAssign&&) = delete;

        int value() const { return value_; }

    private:
        int value_ = 0;
    };

    // Проверяет, что конструктор по умолчанию создаёт пустой массив с ёмкостью 8.
    TEST(ArrayTest, DefaultConstructorIsEmpty) {
        Array<int> a;
        EXPECT_EQ(0, a.size());
        EXPECT_TRUE(a.empty());
        EXPECT_EQ(Array<int>::kDefaultCapacity, a.capacity());
    }

    // Проверяет, что Array(capacity) выделяет ровно заданную ёмкость без элементов.
    TEST(ArrayTest, ConstructorReservesRequestedCapacity) {
        Array<int> a(42);
        EXPECT_EQ(0, a.size());
        EXPECT_EQ(42, a.capacity());
    }

    // Проверяет вставку в конец: возвращаемый индекс и порядок элементов.
    TEST(ArrayTest, InsertAppendsAndReturnsIndex) {
        Array<int> a;
        EXPECT_EQ(0, a.insert(10));
        EXPECT_EQ(1, a.insert(20));
        EXPECT_EQ(2, a.insert(30));
        ASSERT_EQ(3, a.size());
        EXPECT_EQ(10, a[0]);
        EXPECT_EQ(20, a[1]);
        EXPECT_EQ(30, a[2]);
    }

    // Проверяет вставку в середину и сдвиг элементов вправо.
    TEST(ArrayTest, InsertAtPositionShiftsElementsRight) {
        Array<int> a;
        for (int i = 0; i < 5; ++i) {
            a.insert(i);
        }
        EXPECT_EQ(1, a.insert(1, 100));
        ASSERT_EQ(6, a.size());
        const int expected[] = { 0, 100, 1, 2, 3, 4 };
        for (int i = 0; i < 6; ++i) {
            EXPECT_EQ(expected[i], a[i]) << "index " << i;
        }
    }

    // Проверяет рост capacity в 2 раза при заполнении и сохранение элементов.
    TEST(ArrayTest, GrowthDoublesCapacityAndKeepsElements) {
        Array<int> a(2);
        a.insert(1);
        a.insert(2);
        ASSERT_EQ(2, a.capacity());
        a.insert(3);
        EXPECT_EQ(4, a.capacity());
        EXPECT_EQ(3, a.size());
        EXPECT_EQ(1, a[0]);
        EXPECT_EQ(2, a[1]);
        EXPECT_EQ(3, a[2]);
    }

    // Проверяет 1000 вставок: многократный рост не нарушает порядок.
    TEST(ArrayTest, ManyInsertsPreserveOrder) {
        Array<int> a;
        for (int i = 0; i < 1000; ++i) {
            EXPECT_EQ(i, a.insert(i));
        }
        ASSERT_EQ(1000, a.size());
        for (int i = 0; i < 1000; ++i) {
            EXPECT_EQ(i, a[i]);
        }
    }

    // Проверяет массив с capacity 0 и рост при первой вставке.
    TEST(ArrayTest, ZeroCapacityArrayGrowsOnFirstInsert) {
        Array<int> a(0);
        EXPECT_EQ(0, a.capacity());
        a.insert(7);
        EXPECT_EQ(1, a.size());
        EXPECT_EQ(7, a[0]);
        EXPECT_GE(a.capacity(), 1);
    }

    // Проверяет удаление из середины, сдвиг влево и сохранение capacity.
    TEST(ArrayTest, RemoveShiftsElementsLeftAndKeepsCapacity) {
        Array<int> a;
        for (int i = 0; i < 5; ++i) {
            a.insert(i * 10);
        }
        const int capacity_before = a.capacity();
        a.remove(2);
        ASSERT_EQ(4, a.size());
        EXPECT_EQ(capacity_before, a.capacity());
        const int expected[] = { 0, 10, 30, 40 };
        for (int i = 0; i < 4; ++i) {
            EXPECT_EQ(expected[i], a[i]) << "index " << i;
        }
    }

    // Проверяет удаление последнего элемента без сдвига.
    TEST(ArrayTest, RemoveLastElement) {
        Array<int> a;
        a.insert(1);
        a.insert(2);
        a.remove(1);
        ASSERT_EQ(1, a.size());
        EXPECT_EQ(1, a[0]);
    }

    // Проверяет, что operator[] позволяет читать и изменять элемент.
    TEST(ArrayTest, SubscriptAllowsReadAndWrite) {
        Array<int> a;
        a.insert(5);
        a[0] = 50;
        EXPECT_EQ(50, a[0]);
    }

    // Проверяет прямой итератор: обход всех элементов по порядку.
    TEST(ArrayTest, ForwardIteratorVisitsEveryElement) {
        Array<int> a;
        for (int i = 1; i <= 5; ++i) {
            a.insert(i);
        }
        std::vector<int> visited;
        for (auto it = a.iterator(); it.hasNext(); it.next()) {
            visited.push_back(it.get());
        }
        EXPECT_EQ((std::vector<int>{1, 2, 3, 4, 5}), visited);
    }

    // Проверяет обратный итератор: обход элементов с конца.
    TEST(ArrayTest, ReverseIteratorVisitsElementsBackwards) {
        Array<int> a;
        for (int i = 1; i <= 5; ++i) {
            a.insert(i);
        }
        std::vector<int> visited;
        for (auto it = a.reverseIterator(); it.hasNext(); it.next()) {
            visited.push_back(it.get());
        }
        EXPECT_EQ((std::vector<int>{5, 4, 3, 2, 1}), visited);
    }

    // Проверяет, что итераторы пустого массива сразу завершены.
    TEST(ArrayTest, IteratorsOnEmptyArrayAreExhausted) {
        Array<int> a;
        EXPECT_FALSE(a.iterator().hasNext());
        EXPECT_FALSE(a.reverseIterator().hasNext());
    }

    // Проверяет, что Iterator::set изменяет элемент массива.
    TEST(ArrayTest, IteratorSetModifiesElement) {
        Array<int> a;
        a.insert(1);
        for (auto it = a.iterator(); it.hasNext(); it.next()) {
            it.set(it.get() * 10);
        }
        EXPECT_EQ(10, a[0]);
    }

    // Проверяет, что const-итератор возвращает const T&.
    TEST(ArrayTest, ConstIteratorYieldsConstReference) {
        Array<int> a;
        a.insert(1);
        const Array<int>& const_ref = a;
        auto it = const_ref.iterator();
        static_assert(std::is_same_v<decltype(it.get()), const int&>);
        ASSERT_TRUE(it.hasNext());
        EXPECT_EQ(1, it.get());
    }

    // Проверяет работу range-for: чтение и изменение элементов.
    TEST(ArrayTest, RangeForIteration) {
        Array<int> a;
        for (int i = 1; i <= 4; ++i) {
            a.insert(i);
        }
        int sum = 0;
        for (const int& value : a) {
            sum += value;
        }
        EXPECT_EQ(10, sum);

        for (int& value : a) {
            value *= 2;
        }
        EXPECT_EQ(2, a[0]);
        EXPECT_EQ(8, a[3]);
    }

    // Проверяет глубокое копирование: копия не зависит от оригинала.
    TEST(ArrayTest, CopyConstructorPerformsDeepCopy) {
        Array<int> a;
        a.insert(1);
        a.insert(2);
        Array<int> copy(a);
        copy[0] = 100;
        EXPECT_EQ(1, a[0]);
        ASSERT_EQ(2, copy.size());
        EXPECT_EQ(100, copy[0]);
    }

    // Проверяет копирующее присваивание: замена содержимого и глубокая копия.
    TEST(ArrayTest, CopyAssignmentReplacesContents) {
        Array<int> a;
        a.insert(1);
        a.insert(2);
        a.insert(3);
        Array<int> b;
        b.insert(9);
        b = a;
        ASSERT_EQ(3, b.size());
        b[0] = 42;
        EXPECT_EQ(1, a[0]);
    }

    // Проверяет безопасность самоприсваивания a = a.
    TEST(ArrayTest, SelfAssignmentIsSafe) {
        Array<int> a;
        a.insert(5);
        Array<int>& alias = a;
        a = alias;
        ASSERT_EQ(1, a.size());
        EXPECT_EQ(5, a[0]);
    }

    // Проверяет перемещающий конструктор: буфер переходит, источник пуст.
    TEST(ArrayTest, MoveConstructorTransfersElements) {
        Array<int> a;
        a.insert(1);
        a.insert(2);
        Array<int> moved(std::move(a));
        ASSERT_EQ(2, moved.size());
        EXPECT_EQ(1, moved[0]);
        EXPECT_EQ(0, a.size());  // источник остаётся валидным и пустым
    }

    // Проверяет перемещающее присваивание: буфер переходит, источник пуст.
    TEST(ArrayTest, MoveAssignmentTransfersElements) {
        Array<int> a;
        a.insert(1);
        Array<int> b;
        b.insert(9);
        b = std::move(a);
        ASSERT_EQ(1, b.size());
        EXPECT_EQ(1, b[0]);
        EXPECT_EQ(0, a.size());
    }

    // Проверяет жизненный цикл: конструкторы и деструкторы без утечек.
    TEST(ArrayTest, ElementsAreConstructedAndDestroyed) {
        ASSERT_EQ(0, Tracked::live_count);
        {
            Array<Tracked> a;
            for (int i = 0; i < 20; ++i) {
                a.insert(Tracked(i));
            }
            EXPECT_EQ(20, Tracked::live_count);
            a.remove(0);
            EXPECT_EQ(19, Tracked::live_count);
        }
        EXPECT_EQ(0, Tracked::live_count);  // ни утечек, ни двойных удалений
    }

    // Проверяет, что многократная релокация не создаёт утечек.
    TEST(ArrayTest, ReallocationDoesNotLeak) {
        ASSERT_EQ(0, Tracked::live_count);
        {
            Array<Tracked> a(1);
            for (int i = 0; i < 50; ++i) {
                a.insert(Tracked(i));
            }
            EXPECT_EQ(50, Tracked::live_count);
        }
        EXPECT_EQ(0, Tracked::live_count);
    }

    // Проверяет релокацию: значения, порядок, capacity и число живых объектов.
    TEST(ArrayTest, ReallocationPreservesValuesAndLifetime) {
        ASSERT_EQ(0, Tracked::live_count);

        Array<Tracked> a(1);
        for (int i = 0; i < 8; ++i) {
            a.insert(Tracked(i));
        }

        ASSERT_EQ(8, a.size());
        EXPECT_EQ(8, a.capacity());
        EXPECT_EQ(8, Tracked::live_count);
        for (int i = 0; i < 8; ++i) {
            EXPECT_EQ(i, a[i].value()) << "index " << i;
        }

        a.insert(Tracked(8));

        ASSERT_EQ(9, a.size());
        EXPECT_EQ(16, a.capacity());
        EXPECT_EQ(9, Tracked::live_count);
        for (int i = 0; i < 9; ++i) {
            EXPECT_EQ(i, a[i].value()) << "index " << i;
        }
    }

    // Проверяет вставку элемента из самого массива без висячей ссылки.
    TEST(ArrayTest, InsertingElementOfItselfIsSafe) {
        Array<int> a;
        a.insert(1);
        a.insert(2);
        a.insert(3);
        a.insert(0, a[2]);
        ASSERT_EQ(4, a.size());
        EXPECT_EQ(3, a[0]);
        EXPECT_EQ(1, a[1]);
        EXPECT_EQ(2, a[2]);
        EXPECT_EQ(3, a[3]);
    }

    // Проверяет вставку из массива одновременно с ростом и сдвигом.
    TEST(ArrayTest, AliasedInsertCausingReallocationIsSafe) {
        Array<int> a(2);
        a.insert(1);
        a.insert(2);
        a.insert(0, a[1]);
        ASSERT_EQ(3, a.size());
        EXPECT_EQ(2, a[0]);
        EXPECT_EQ(1, a[1]);
        EXPECT_EQ(2, a[2]);
    }

    // Проверяет работу с std::string: конструкторы, присваивание и удаление.
    TEST(ArrayTest, WorksWithNonTrivialType) {
        Array<std::string> a;
        a.insert(std::string("alpha"));
        a.insert(0, std::string("beta"));
        ASSERT_EQ(2, a.size());
        EXPECT_EQ("beta", a[0]);
        EXPECT_EQ("alpha", a[1]);
        a[0] = "gamma";
        EXPECT_EQ("gamma", a[0]);
        a.remove(0);
        ASSERT_EQ(1, a.size());
        EXPECT_EQ("alpha", a[0]);
    }

    // Проверяет рост буфера на std::string и сохранность строк после релокации.
    TEST(ArrayTest, StringGrowthPreservesValues) {
        Array<std::string> a(1);
        for (int i = 0; i < 20; ++i) {
            a.insert(std::string("str") + std::to_string(i));
        }

        ASSERT_EQ(20, a.size());
        EXPECT_GE(a.capacity(), 20);
        for (int i = 0; i < 20; ++i) {
            EXPECT_EQ(std::string("str") + std::to_string(i), a[i])
                << "index " << i;
        }

        Array<std::string> copy(a);
        ASSERT_EQ(20, copy.size());
        copy[0] = "changed";
        EXPECT_EQ("str0", a[0]);
        EXPECT_EQ("changed", copy[0]);

        a.remove(0);
        ASSERT_EQ(19, a.size());
        EXPECT_EQ("str1", a[0]);
    }

    // Проверяет, что вставка и удаление не требуют оператора присваивания.
    TEST(ArrayTest, ShiftUsesConstructorsInsteadOfAssignment) {
        Array<CopyConstructibleNoAssign> a(1);
        a.insert(CopyConstructibleNoAssign(1));
        a.insert(CopyConstructibleNoAssign(2));
        a.insert(0, CopyConstructibleNoAssign(0));

        ASSERT_EQ(3, a.size());
        EXPECT_EQ(0, a[0].value());
        EXPECT_EQ(1, a[1].value());
        EXPECT_EQ(2, a[2].value());

        a.remove(1);

        ASSERT_EQ(2, a.size());
        EXPECT_EQ(0, a[0].value());
        EXPECT_EQ(2, a[1].value());
    }

    // Интеграционный тест: вставка, изменение, обход итератором.
    TEST(ArrayTest, AssignmentExample) {
        Array<int> a;
        for (int i = 0; i < 10; ++i) {
            a.insert(i + 1);
        }
        for (int i = 0; i < a.size(); ++i) {
            a[i] *= 2;
        }
        std::vector<int> values;
        for (auto it = a.iterator(); it.hasNext(); it.next()) {
            values.push_back(it.get());
        }
        EXPECT_EQ((std::vector<int>{2, 4, 6, 8, 10, 12, 14, 16, 18, 20}), values);
    }

}  