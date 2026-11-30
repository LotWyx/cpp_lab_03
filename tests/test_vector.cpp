#include "vector.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

using lab::Vector;

TEST(Concept, AcceptsOnlyNumericTypes)
{
    static_assert(lab::Numeric<int>);
    static_assert(lab::Numeric<unsigned long long>);
    static_assert(lab::Numeric<std::int16_t>);
    static_assert(lab::Numeric<float>);
    static_assert(lab::Numeric<double>);

    static_assert(!lab::Numeric<bool>);
    static_assert(!lab::Numeric<char>);
    static_assert(!lab::Numeric<wchar_t>);
    static_assert(!lab::Numeric<char8_t>);
    static_assert(!lab::Numeric<char16_t>);
    static_assert(!lab::Numeric<char32_t>);
    static_assert(!lab::Numeric<std::string>);

    auto can_instantiate = []<typename T>() { return requires { typename Vector<T>; }; };
    EXPECT_TRUE(can_instantiate.template operator()<int>());
    EXPECT_FALSE(can_instantiate.template operator()<char>());
    EXPECT_FALSE(can_instantiate.template operator()<bool>());
}

TEST(Vector, PushBackPopBackAndClear)
{
    Vector<int> v;
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.capacity(), 0u);

    for (int i = 0; i < 100; ++i) {
        v.push_back(i);
    }
    EXPECT_EQ(v.size(), 100u);
    EXPECT_EQ(v.capacity(), 128u);
    EXPECT_EQ(v.front(), 0);
    EXPECT_EQ(v.back(), 99);
    EXPECT_EQ(v[50], 50);
    EXPECT_THROW((void)v.at(100), std::out_of_range);

    Vector<int> full{1, 2, 3, 4};
    full.push_back(full[0]);
    EXPECT_EQ(full.back(), 1);

    v.pop_back();
    EXPECT_EQ(v.size(), 99u);
    EXPECT_EQ(v.back(), 98);

    v.clear();
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.capacity(), 128u);
    EXPECT_THROW(v.pop_back(), std::out_of_range);
}

TEST(Vector, CopyAndMove)
{
    Vector<int> original{1, 2, 3};

    Vector<int> copy(original);
    copy[0] = 100;
    EXPECT_EQ(original[0], 1);
    EXPECT_NE(original.data(), copy.data());

    Vector<int> assigned{7, 8};
    assigned = original;
    EXPECT_EQ(assigned, original);

    const int* buffer = original.data();
    Vector<int> moved(std::move(original));
    EXPECT_EQ(moved.data(), buffer);
    EXPECT_TRUE(original.empty());
    EXPECT_EQ(original.capacity(), 0u);

    Vector<int> target{9};
    target = std::move(moved);
    EXPECT_EQ(target.data(), buffer);
    EXPECT_EQ(target, (Vector<int>{1, 2, 3}));
    EXPECT_TRUE(moved.empty());
}

TEST(Iterator, RandomAccessOperations)
{
    static_assert(std::random_access_iterator<Vector<int>::iterator>);
    static_assert(std::contiguous_iterator<Vector<int>::iterator>);
    static_assert(std::is_same_v<std::iterator_traits<Vector<int>::iterator>::value_type, int>);

    Vector<int> v{10, 20, 30, 40, 50};
    auto it = v.begin();
    EXPECT_EQ(*it, 10);
    EXPECT_EQ(*++it, 20);
    EXPECT_EQ(*it++, 20);
    EXPECT_EQ(*it, 30);
    EXPECT_EQ(*--it, 20);
    EXPECT_EQ(*(it + 2), 40);
    EXPECT_EQ(*(2 + it), 40);
    EXPECT_EQ(it[3], 50);
    EXPECT_EQ(v.end() - v.begin(), 5);
    EXPECT_TRUE(v.begin() < v.end());

    Vector<int>::const_iterator cit = v.begin();
    EXPECT_EQ(*cit, 10);
}

TEST(Algorithms, SortFindForEach)
{
    Vector<int> v{5, 3, 9, 1, 7};

    std::sort(v.begin(), v.end());
    EXPECT_EQ(v, (Vector<int>{1, 3, 5, 7, 9}));

    auto found = std::find(v.begin(), v.end(), 7);
    ASSERT_NE(found, v.end());
    EXPECT_EQ(found - v.begin(), 3);
    EXPECT_EQ(std::find(v.begin(), v.end(), 42), v.end());

    int sum = 0;
    std::for_each(v.begin(), v.end(), [&sum](int x) { sum += x; });
    EXPECT_EQ(sum, 25);
}
