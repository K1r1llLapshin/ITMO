#ifndef DYNAMIC_ARRAY_ARRAY_H_
#define DYNAMIC_ARRAY_ARRAY_H_

#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>

namespace dynamic_array {
    template <typename T>
    class Array final {
    private:

        T* data_;
        int size_;
        int capacity_;

        static T* Allocate(int capacity);

        static void DestroyRange(T* data, int count);

        static void ConstructMoving(T* destination, T& source);
        static void AssignMoving(T* destination, T& source);

        void Grow();

        bool Contains(const T* element) const;
    
    public:

        static constexpr int kDefaultCapacity = 8;
        static constexpr int kGrowth = 2;

        template <bool IsConst>
        class BasicIterator;

        using Iterator = BasicIterator<false>;
        using ConstIterator = BasicIterator<true>;

        Array();
        explicit Array(int capacity);
        ~Array();

        Array(const Array& other);
        Array(Array&& other) noexcept;
        Array& operator=(const Array& other);
        Array& operator=(Array&& other) noexcept;

        int insert(const T& value);
        int insert(int index, const T& value);

        void remove(int index);

        const T& operator[](int index) const;
        T& operator[](int index);

        int size() const { return size_; }
        int capacity() const { return capacity_; }
        bool empty() const { return size_ == 0; }

        Iterator iterator() { return Iterator(this, 0, 1); }
        ConstIterator iterator() const { return ConstIterator(this, 0, 1); }

        Iterator reverseIterator() { return Iterator(this, size_ - 1, -1); }
        ConstIterator reverseIterator() const {
            return ConstIterator(this, size_ - 1, -1);
        }

        Iterator begin() { return iterator(); }
        ConstIterator begin() const { return iterator(); }
        ConstIterator cbegin() const { return iterator(); }
        Iterator end() { return Iterator(this, size_, 1); }
        ConstIterator end() const { return ConstIterator(this, size_, 1); }
        ConstIterator cend() const { return ConstIterator(this, size_, 1); }

        void swap(Array& other) noexcept;
    };

    // Работа с памятью

    template <typename T>
    T* Array<T>::Allocate(int capacity) {
        assert(capacity > 0);
        const std::size_t bytes = sizeof(T) * static_cast<std::size_t>(capacity);
        void* raw = std::malloc(bytes);
        if (raw == nullptr) {
            std::fprintf(stderr, "Array: cannot allocate %zu bytes\n", bytes);
            std::abort();
        }
        return static_cast<T*>(raw);
    }

    template <typename T>
    void Array<T>::DestroyRange(T* data, int count) {
        for (int i = 0; i < count; ++i) {
            data[i].~T();
        }
    }

    template <typename T>
    void Array<T>::ConstructMoving(T* destination, T& source) {
        if constexpr (std::is_move_constructible_v<T>) {
            new (destination) T(std::move(source));
        }
        else {
            new (destination) T(source);
        }
    }

    template <typename T>
    void Array<T>::AssignMoving(T* destination, T& source) {
        if constexpr (std::is_move_assignable_v<T>) {
            *destination = std::move(source);
        }
        else {
            *destination = source;
        }
    }

    template <typename T>
    void Array<T>::Grow() {
        const int new_capacity =
            capacity_ == 0 ? kDefaultCapacity : capacity_ * kGrowth;
        T* new_data = Allocate(new_capacity);
        for (int i = 0; i < size_; ++i) {
            ConstructMoving(new_data + i, data_[i]);
            data_[i].~T(); 
        }
        std::free(data_);
        data_ = new_data;
        capacity_ = new_capacity;
    }

    template <typename T>
    bool Array<T>::Contains(const T* element) const {
        return size_ > 0 && element >= data_ && element < data_ + size_;
    }

    // Особые функции-члены

    template <typename T>
    void Array<T>::swap(Array& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    template <typename T>
    Array<T>::Array() : Array(kDefaultCapacity) {}

    template <typename T>
    Array<T>::Array(int capacity)
        : data_(nullptr), size_(0), capacity_(capacity > 0 ? capacity : 0) {
        if (capacity < 0) {
            std::fprintf(stderr,
                "Array: capacity must be non-negative, got %d\n",
                capacity);
            std::abort();
        }
        if (capacity_ > 0) {
            data_ = Allocate(capacity_);
        }
    }

    template <typename T>
    Array<T>::~Array() {
        DestroyRange(data_, size_);
        std::free(data_);
    }

    template <typename T>
    Array<T>::Array(const Array& other)
        : data_(nullptr), size_(0), capacity_(other.capacity_) {
        if (capacity_ > 0) {
            data_ = Allocate(capacity_);
        }
        for (int i = 0; i < other.size_; ++i) {
            new (data_ + i) T(other.data_[i]);
        }
        size_ = other.size_;
    }

    template <typename T>
    Array<T>::Array(Array&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    template <typename T>
    Array<T>& Array<T>::operator=(const Array& other) {
        if (this != &other) {
            Array copy(other);
            swap(copy);  
        }
        return *this;
    }

    template <typename T>
    Array<T>& Array<T>::operator=(Array&& other) noexcept {
        if (this != &other) {
            Array moved(std::move(other));
            swap(moved);
        }
        return *this;
    }

    // Вставка и удаление

    template <typename T>
    int Array<T>::insert(const T& value) {
        return insert(size_, value);
    }

    template <typename T>
    int Array<T>::insert(int index, const T& value) {
        assert(index >= 0 && index <= size_);

        std::optional<T> owned_copy;
        if (Contains(&value)) {
            owned_copy.emplace(value);
        }
        const T& source = owned_copy.has_value() ? *owned_copy : value;

        if (size_ == capacity_) {
            Grow();
        }

        if (index == size_) {
            new (data_ + size_) T(source);
            ++size_;
            return index;
        }

        ConstructMoving(data_ + size_, data_[size_ - 1]);
        for (int i = size_ - 1; i > index; --i) {
            AssignMoving(data_ + i, data_[i - 1]);
        }
        data_[index] = source;
        ++size_;
        return index;
    }

    template <typename T>
    void Array<T>::remove(int index) {
        assert(index >= 0 && index < size_);

        for (int i = index; i + 1 < size_; ++i) {
            AssignMoving(data_ + i, data_[i + 1]);
        }
        data_[size_ - 1].~T();
        --size_;
    }

    // Доступ по индексу

    template <typename T>
    const T& Array<T>::operator[](int index) const {
        assert(index >= 0 && index < size_);

        return data_[index];
    }

    template <typename T>
    T& Array<T>::operator[](int index) {
        assert(index >= 0 && index < size_);

        return data_[index];
    }

    // Итератор

    template <typename T>
    template <bool IsConst>
    class Array<T>::BasicIterator {
    private:
        bool IsInRange() const { return index_ >= 0 && index_ < array_->size(); }

        std::conditional_t<IsConst, const Array*, Array*> array_;
        int index_;
        int step_;

    public:
        using Reference = std::conditional_t<IsConst, const T&, T&>;

        BasicIterator(std::conditional_t<IsConst, const Array*, Array*> array,
            int index, int step)
            : array_(array), index_(index), step_(step) {
        }

        Reference get() const {
            assert(IsInRange());

            return (*array_)[index_];
        }

        void set(const T& value) {
            static_assert(!IsConst, "set() is not supported on ConstIterator");
            assert(IsInRange());

            (*array_)[index_] = value;
        }

        void next() {
            assert(IsInRange());

            index_ += step_;
        }

        bool hasNext() const { return IsInRange(); }

        Reference operator*() const { return get(); }

        BasicIterator& operator++() {
            next();
            return *this;
        }

        BasicIterator operator++(int) {
            BasicIterator previous = *this;
            next();
            return previous;
        }

        bool operator==(const BasicIterator& other) const {
            return array_ == other.array_ && index_ == other.index_;
        }

        bool operator!=(const BasicIterator& other) const {
            return !(*this == other);
        }
    };

}

#endif