#include "pool_allocator.h"
#include "singly_linked_list.h"

#include <iostream>
#include <map>
#include <utility>

template <typename Map>
void fill_factorials(Map& values) {
    int factorial = 1;
    for (int number = 0; number < 10; ++number) {
        values[number] = factorial;
        factorial *= number + 1;
    }
}

int main() {
    std::map<int, int> standard_map;
    fill_factorials(standard_map);

    std::cout << "std::map with std::allocator (key and factorial)\n";
    for (const auto& [number, factorial] : standard_map) {
        std::cout << number << ' ' << factorial << '\n';
    }

    using Allocator = PoolAllocator<std::pair<const int, int>, 10>;
    std::map<int, int, std::less<int>, Allocator> pooled_map;
    fill_factorials(pooled_map);

    std::cout << "\nstd::map with PoolAllocator (key and factorial)\n";
    for (const auto& [number, factorial] : pooled_map) {
        std::cout << number << ' ' << factorial << '\n';
    }

    SinglyLinkedList<int> standard_list;
    SinglyLinkedList<int, PoolAllocator<int, 10>> pooled_list;
    for (int number = 0; number < 10; ++number) {
        standard_list.push_back(number);
        pooled_list.push_back(number);
    }

    std::cout << "\nSingly linked list with PoolAllocator (values in insertion order)\n";
    for (int number : pooled_list) {
        std::cout << number << '\n';
    }
}
