#pragma once

#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace lab {
template <typename T>
concept Numeric =
    (std::integral<T> || std::floating_point<T>)
    && std::copyable<T>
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

template <Numeric T, typename Alloc = std::allocator<T>>
class Vector {
    using alloc_traits = std::allocator_traits<Alloc>;

    static_assert(std::same_as<typename alloc_traits::value_type, T>,
                  "Vector: Alloc::value_type must be T");
    static_assert(std::same_as<typename alloc_traits::pointer, T*>,
                  "Vector: Alloc::pointer must be T*");

public:
    using value_type      = T;
    using allocator_type  = Alloc;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = T&;
    using const_reference = const T&;
    using pointer         = T*;
    using const_pointer   = const T*;
    using iterator        = VectorIterator<T>;
    using const_iterator  = VectorIterator<const T>;

    Vector() noexcept(noexcept(Alloc())) = default;

    explicit Vector(const Alloc& alloc) noexcept : alloc_(alloc) {}

    explicit Vector(size_type count, const T& value = T(), const Alloc& alloc = Alloc())
        : alloc_(alloc)
    {
        init_fill(count, value);
    }

    Vector(std::initializer_list<T> init, const Alloc& alloc = Alloc())
        : alloc_(alloc)
    {
        init_copy(init.begin(), init.end(), init.size());
    }

    Vector(const Vector& other)
        : alloc_(alloc_traits::select_on_container_copy_construction(other.alloc_))
    {
        init_copy(other.data_, other.data_ + other.size_, other.size_);
    }

    Vector(const Vector& other, const Alloc& alloc)
        : alloc_(alloc)
    {
        init_copy(other.data_, other.data_ + other.size_, other.size_);
    }

    Vector(Vector&& other) noexcept
        : alloc_(std::move(other.alloc_)),
          data_(std::exchange(other.data_, nullptr)),
          size_(std::exchange(other.size_, 0)),
          capacity_(std::exchange(other.capacity_, 0))
    {
    }

    ~Vector()
    {
        clear();
        deallocate(data_, capacity_);
    }

    Vector& operator=(const Vector& other)
    {
        if (this != &other) {
            Vector copy(other, alloc_traits::propagate_on_container_copy_assignment::value
                                   ? other.alloc_
                                   : alloc_);
            swap_all(copy);
        }
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept(
        alloc_traits::propagate_on_container_move_assignment::value ||
        alloc_traits::is_always_equal::value)
    {
        if (this == &other) {
            return *this;
        }
        clear();
        if constexpr (alloc_traits::propagate_on_container_move_assignment::value) {
            deallocate(data_, capacity_);
            alloc_ = std::move(other.alloc_);
            steal(other);
        } else {
            if (alloc_ == other.alloc_) {
                deallocate(data_, capacity_);
                steal(other);
            } else {
                reserve(other.size_);
                construct_range(data_, std::make_move_iterator(other.data_),
                                std::make_move_iterator(other.data_ + other.size_));
                size_ = other.size_;
                other.clear();
            }
        }
        return *this;
    }

    allocator_type get_allocator() const noexcept { return alloc_; }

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
            destroy_range(data_ + new_size, data_ + size_);
        } else if (new_size > size_) {
            reserve(new_size);
            construct_fill(data_ + size_, new_size - size_, value);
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
            alloc_traits::construct(alloc_, data_ + size_, std::move(value));
        } else {
            alloc_traits::construct(alloc_, data_ + size_, std::forward<Args>(args)...);
        }
        return data_[size_++];
    }

    void pop_back()
    {
        if (empty()) {
            throw std::out_of_range("Vector::pop_back: vector is empty");
        }
        --size_;
        alloc_traits::destroy(alloc_, data_ + size_);
    }

    void clear() noexcept
    {
        destroy_range(data_, data_ + size_);
        size_ = 0;
    }

    void swap(Vector& other) noexcept
    {
        if constexpr (alloc_traits::propagate_on_container_swap::value) {
            using std::swap;
            swap(alloc_, other.alloc_);
        }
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
    pointer allocate(size_type count)
    {
        if (count == 0) {
            return nullptr;
        }
        return alloc_traits::allocate(alloc_, count);
    }

    void deallocate(pointer ptr, size_type count) noexcept
    {
        if (ptr != nullptr) {
            alloc_traits::deallocate(alloc_, ptr, count);
        }
    }

    void destroy_range(pointer first, pointer last) noexcept
    {
        for (; first != last; ++first) {
            alloc_traits::destroy(alloc_, first);
        }
    }

    template <typename It>
    void construct_range(pointer dest, It first, It last)
    {
        pointer current = dest;
        try {
            for (; first != last; ++first, ++current) {
                alloc_traits::construct(alloc_, current, *first);
            }
        } catch (...) {
            destroy_range(dest, current);
            throw;
        }
    }

    void construct_fill(pointer dest, size_type count, const T& value)
    {
        pointer current = dest;
        try {
            for (; count > 0; --count, ++current) {
                alloc_traits::construct(alloc_, current, value);
            }
        } catch (...) {
            destroy_range(dest, current);
            throw;
        }
    }

    template <typename It>
    void init_copy(It first, It last, size_type count)
    {
        data_ = allocate(count);
        capacity_ = count;
        try {
            construct_range(data_, first, last);
        } catch (...) {
            deallocate(data_, capacity_);
            data_ = nullptr;
            capacity_ = 0;
            throw;
        }
        size_ = count;
    }

    void init_fill(size_type count, const T& value)
    {
        data_ = allocate(count);
        capacity_ = count;
        try {
            construct_fill(data_, count, value);
        } catch (...) {
            deallocate(data_, capacity_);
            data_ = nullptr;
            capacity_ = 0;
            throw;
        }
        size_ = count;
    }

    void reallocate(size_type new_capacity)
    {
        pointer new_data = allocate(new_capacity);
        try {
            construct_range(new_data, std::make_move_iterator(data_),
                            std::make_move_iterator(data_ + size_));
        } catch (...) {
            deallocate(new_data, new_capacity);
            throw;
        }
        destroy_range(data_, data_ + size_);
        deallocate(data_, capacity_);
        data_ = new_data;
        capacity_ = new_capacity;
    }

    void steal(Vector& other) noexcept
    {
        data_     = std::exchange(other.data_, nullptr);
        size_     = std::exchange(other.size_, 0);
        capacity_ = std::exchange(other.capacity_, 0);
    }

    void swap_all(Vector& other) noexcept
    {
        using std::swap;
        swap(alloc_, other.alloc_);
        swap(data_, other.data_);
        swap(size_, other.size_);
        swap(capacity_, other.capacity_);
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

    Alloc alloc_;
    pointer data_ = nullptr;
    size_type size_ = 0;
    size_type capacity_ = 0;
};

template <Numeric T, typename Alloc>
void swap(Vector<T, Alloc>& a, Vector<T, Alloc>& b) noexcept
{
    a.swap(b);
}

static_assert(std::random_access_iterator<Vector<int>::iterator>);
static_assert(std::contiguous_iterator<Vector<int>::iterator>);
static_assert(std::random_access_iterator<Vector<int>::const_iterator>);
static_assert(std::same_as<std::iterator_traits<Vector<int>::iterator>::iterator_category,
                           std::random_access_iterator_tag>);

}
