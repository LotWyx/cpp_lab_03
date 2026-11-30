#include "vector.h"

#include <algorithm>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string_view>

namespace {
template <typename T>
void print(std::string_view title, const lab::Vector<T>& v)
{
    std::cout << title << " [size=" << v.size() << ", capacity=" << v.capacity() << "]: ";
    for (auto it = v.begin(); it != v.end(); ++it) {
        std::cout << *it << ' ';
    }
    std::cout << '\n';
}

void section(std::string_view name)
{
    std::cout << "\n=== " << name << " ===\n";
}

}

int main()
{
    section("1. push_back and capacity growth");
    lab::Vector<int> numbers;
    std::cout << "empty() = " << std::boolalpha << numbers.empty() << '\n';
    const int values[] = {42, 7, 19, 3, 88, 25, 61, 14, 50, 9};
    for (int value : values) {
        numbers.push_back(value);
        std::cout << "push_back(" << value << ") -> size=" << numbers.size()
                  << ", capacity=" << numbers.capacity() << '\n';
    }
    print("numbers", numbers);

    section("2. Element access");
    std::cout << "front() = " << numbers.front() << ", back() = " << numbers.back() << '\n';
    std::cout << "numbers[2] = " << numbers[2] << ", numbers.at(4) = " << numbers.at(4) << '\n';
    try {
        std::cout << numbers.at(100) << '\n';
    } catch (const std::out_of_range& e) {
        std::cout << "at(100) threw std::out_of_range: " << e.what() << '\n';
    }

    section("3. pop_back");
    numbers.pop_back();
    numbers.pop_back();
    print("after 2x pop_back", numbers);

    section("4. Copy");
    lab::Vector<int> copy = numbers;
    copy[0] = -1;
    print("original", numbers);
    print("copy (copy[0] = -1)", copy);
    lab::Vector<int> assigned;
    assigned = numbers;
    print("copy-assigned", assigned);

    section("5. Move");
    lab::Vector<int> moved = std::move(copy);
    print("moved", moved);
    print("source after move", copy);
    lab::Vector<int> move_assigned;
    move_assigned = std::move(moved);
    print("move-assigned", move_assigned);
    print("source after move", moved);

    section("6. reserve / resize / clear");
    lab::Vector<int> sized{1, 2, 3};
    sized.reserve(20);
    print("reserve(20)", sized);
    sized.resize(6, 7);
    print("resize(6, 7)", sized);
    sized.resize(2);
    print("resize(2)", sized);
    sized.clear();
    print("clear()", sized);

    section("7. Iterators and STL algorithms");
    std::cout << "range-for: ";
    for (int x : numbers) {
        std::cout << x << ' ';
    }
    std::cout << '\n';

    std::cout << "reverse:   ";
    for (auto it = numbers.end(); it != numbers.begin();) {
        --it;
        std::cout << *it << ' ';
    }
    std::cout << '\n';

    std::sort(numbers.begin(), numbers.end());
    print("std::sort", numbers);

    auto found = std::find(numbers.begin(), numbers.end(), 25);
    if (found != numbers.end()) {
        std::cout << "std::find(25): found at index " << (found - numbers.begin()) << '\n';
    }
    auto missing = std::find(numbers.begin(), numbers.end(), 1000);
    std::cout << "std::find(1000): " << (missing == numbers.end() ? "not found" : "found") << '\n';

    std::for_each(numbers.begin(), numbers.end(), [](int& x) { x *= 10; });
    print("std::for_each(x *= 10)", numbers);

    std::cout << "std::accumulate = " << std::accumulate(numbers.begin(), numbers.end(), 0) << '\n';
    auto it = numbers.begin();
    std::cout << "it[3] = " << it[3] << ", *(it + 5) = " << *(it + 5)
              << ", end - begin = " << (numbers.end() - numbers.begin()) << '\n';

    section("8. Concept Numeric");
    lab::Vector<double> doubles{3.5, -1.25, 2.0};
    std::sort(doubles.begin(), doubles.end());
    print("Vector<double> sorted", doubles);
    std::cout << "Numeric<int>    = " << lab::Numeric<int> << '\n'
              << "Numeric<double> = " << lab::Numeric<double> << '\n'
              << "Numeric<long>   = " << lab::Numeric<long> << '\n'
              << "Numeric<char>   = " << lab::Numeric<char> << '\n'
              << "Numeric<bool>   = " << lab::Numeric<bool> << '\n';

    return 0;
}
