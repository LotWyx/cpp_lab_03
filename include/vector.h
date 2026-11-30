#pragma once

#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace lab {
template <typename T>
concept Numeric =
    (std::integral<T> || std::floating_point<T>)
    && !std::same_as<std::remove_cv_t<T>, bool>
    && !std::same_as<std::remove_cv_t<T>, char>
    && !std::same_as<std::remove_cv_t<T>, signed char>
    && !std::same_as<std::remove_cv_t<T>, unsigned char>
    && !std::same_as<std::remove_cv_t<T>, wchar_t>
    && !std::same_as<std::remove_cv_t<T>, char8_t>
    && !std::same_as<std::remove_cv_t<T>, char16_t>
    && !std::same_as<std::remove_cv_t<T>, char32_t>;

template <typename T>
class VectorIterator {
public:
    using iterator_category = std::random_access_iterator_tag;
    using iterator_concept  = std::contiguous_iterator_tag;
    using value_type        = std::remove_cv_t<T>;
    using difference_type   = std::ptrdiff_t;
    using pointer           = T*;
    using reference         = T&;

    VectorIterator() noexcept = default;
    explicit VectorIterator(pointer ptr) noexcept : ptr_(ptr) {}

    template <typename U>
        requires std::same_as<const U, T> && (!std::same_as<U, T>)
    VectorIterator(const VectorIterator<U>& other) noexcept : ptr_(other.base()) {}

    pointer base() const noexcept { return ptr_; }

    reference operator*() const noexcept { return *ptr_; }
    pointer operator->() const noexcept { return ptr_; }
    reference operator[](difference_type n) const noexcept { return ptr_[n]; }

    VectorIterator& operator++() noexcept { ++ptr_; return *this; }
    VectorIterator operator++(int) noexcept { VectorIterator tmp = *this; ++ptr_; return tmp; }
    VectorIterator& operator--() noexcept { --ptr_; return *this; }
    VectorIterator operator--(int) noexcept { VectorIterator tmp = *this; --ptr_; return tmp; }

    VectorIterator& operator+=(difference_type n) noexcept { ptr_ += n; return *this; }
    VectorIterator& operator-=(difference_type n) noexcept { ptr_ -= n; return *this; }

    friend VectorIterator operator+(VectorIterator it, difference_type n) noexcept { return it += n; }
    friend VectorIterator operator+(difference_type n, VectorIterator it) noexcept { return it += n; }
    friend VectorIterator operator-(VectorIterator it, difference_type n) noexcept { return it -= n; }

    friend difference_type operator-(const VectorIterator& a, const VectorIterator& b) noexcept
    {
        return a.ptr_ - b.ptr_;
    }

    friend bool operator==(const VectorIterator& a, const VectorIterator& b) noexcept = default;
    friend std::strong_ordering operator<=>(const VectorIterator& a, const VectorIterator& b) noexcept
    {
        return std::compare_three_way{}(a.ptr_, b.ptr_);
    }

private:
    pointer ptr_ = nullptr;
};

template <Numeric T>
class Vector {
public:
    using value_type      = T;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = T&;
    using const_reference = const T&;
    using pointer         = T*;
    using const_pointer   = const T*;
    using iterator        = VectorIterator<T>;
    using const_iterator  = VectorIterator<const T>;

    Vector() noexcept = default;

    explicit Vector(size_type count, const T& value = T())
        : data_(allocate(count)), capacity_(count)
    {
        std::uninitialized_fill_n(data_, count, value);
        size_ = count;
    }

    Vector(std::initializer_list<T> init)
        : data_(allocate(init.size())), capacity_(init.size())
    {
        std::uninitialized_copy(init.begin(), init.end(), data_);
        size_ = init.size();
    }

    Vector(const Vector& other)
        : data_(allocate(other.size_)), capacity_(other.size_)
    {
        std::uninitialized_copy(other.data_, other.data_ + other.size_, data_);
        size_ = other.size_;
    }

    Vector(Vector&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)),
          size_(std::exchange(other.size_, 0)),
          capacity_(std::exchange(other.capacity_, 0))
    {
    }

    ~Vector()
    {
        clear();
        deallocate(data_);
    }

    Vector& operator=(const Vector& other)
    {
        if (this != &other) {
            Vector copy(other);
            swap(copy);
        }
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept
    {
        if (this != &other) {
            clear();
            deallocate(data_);
            data_     = std::exchange(other.data_, nullptr);
            size_     = std::exchange(other.size_, 0);
            capacity_ = std::exchange(other.capacity_, 0);
        }
        return *this;
    }

    [[nodiscard]] size_type size() const noexcept { return size_; }
    [[nodiscard]] size_type capacity() const noexcept { return capacity_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    void reserve(size_type new_capacity)
    {
        if (new_capacity > capacity_) {
            reallocate(new_capacity);
        }
    }

    void resize(size_type new_size, const T& value = T())
    {
        if (new_size < size_) {
            std::destroy(data_ + new_size, data_ + size_);
        } else if (new_size > size_) {
            reserve(new_size);
            std::uninitialized_fill(data_ + size_, data_ + new_size, value);
        }
        size_ = new_size;
    }

    void shrink_to_fit()
    {
        if (capacity_ > size_) {
            reallocate(size_);
        }
    }

    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    template <typename... Args>
    reference emplace_back(Args&&... args)
    {
        if (size_ == capacity_) {
            T value(std::forward<Args>(args)...);
            reallocate(grow_capacity());
            std::construct_at(data_ + size_, std::move(value));
        } else {
            std::construct_at(data_ + size_, std::forward<Args>(args)...);
        }
        return data_[size_++];
    }

    void pop_back()
    {
        if (empty()) {
            throw std::out_of_range("Vector::pop_back: vector is empty");
        }
        --size_;
        std::destroy_at(data_ + size_);
    }

    void clear() noexcept
    {
        std::destroy(data_, data_ + size_);
        size_ = 0;
    }

    void swap(Vector& other) noexcept
    {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    reference operator[](size_type index) noexcept { return data_[index]; }
    const_reference operator[](size_type index) const noexcept { return data_[index]; }

    reference at(size_type index)
    {
        check_index(index);
        return data_[index];
    }

    const_reference at(size_type index) const
    {
        check_index(index);
        return data_[index];
    }

    reference front() { check_not_empty("front"); return data_[0]; }
    const_reference front() const { check_not_empty("front"); return data_[0]; }
    reference back() { check_not_empty("back"); return data_[size_ - 1]; }
    const_reference back() const { check_not_empty("back"); return data_[size_ - 1]; }

    pointer data() noexcept { return data_; }
    const_pointer data() const noexcept { return data_; }

    iterator begin() noexcept { return iterator(data_); }
    iterator end() noexcept { return iterator(data_ + size_); }
    const_iterator begin() const noexcept { return const_iterator(data_); }
    const_iterator end() const noexcept { return const_iterator(data_ + size_); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

    friend bool operator==(const Vector& a, const Vector& b)
    {
        return std::equal(a.begin(), a.end(), b.begin(), b.end());
    }

private:
    static pointer allocate(size_type count)
    {
        if (count == 0) {
            return nullptr;
        }
        return static_cast<pointer>(::operator new(count * sizeof(T)));
    }

    static void deallocate(pointer ptr) noexcept { ::operator delete(ptr); }

    void reallocate(size_type new_capacity)
    {
        pointer new_data = allocate(new_capacity);
        try {
            std::uninitialized_move(data_, data_ + size_, new_data);
        } catch (...) {
            deallocate(new_data);
            throw;
        }
        std::destroy(data_, data_ + size_);
        deallocate(data_);
        data_ = new_data;
        capacity_ = new_capacity;
    }

    size_type grow_capacity() const noexcept { return capacity_ == 0 ? 1 : capacity_ * 2; }

    void check_index(size_type index) const
    {
        if (index >= size_) {
            throw std::out_of_range("Vector::at: index " + std::to_string(index) +
                                    " is out of range (size " + std::to_string(size_) + ")");
        }
    }

    void check_not_empty(const char* method) const
    {
        if (empty()) {
            throw std::out_of_range(std::string("Vector::") + method + ": vector is empty");
        }
    }

    pointer data_ = nullptr;
    size_type size_ = 0;
    size_type capacity_ = 0;
};

template <Numeric T>
void swap(Vector<T>& a, Vector<T>& b) noexcept
{
    a.swap(b);
}

static_assert(std::random_access_iterator<Vector<int>::iterator>);
static_assert(std::contiguous_iterator<Vector<int>::iterator>);
static_assert(std::random_access_iterator<Vector<int>::const_iterator>);
static_assert(std::same_as<std::iterator_traits<Vector<int>::iterator>::iterator_category,
                           std::random_access_iterator_tag>);

}
