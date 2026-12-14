#pragma once

#include <cstddef>
#include <iterator>
#include <memory>

template <typename T, typename Allocator = std::allocator<T>>
class SinglyLinkedList {
    struct Node {
        explicit Node(const T& value) : value(value) {}

        T value;
        Node* next = nullptr;
    };

    using NodeAllocator = typename std::allocator_traits<Allocator>::template rebind_alloc<Node>;
    using NodeTraits = std::allocator_traits<NodeAllocator>;

public:
    class ConstIterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        ConstIterator() = default;

        reference operator*() const { return node->value; }
        pointer operator->() const { return std::addressof(node->value); }

        ConstIterator& operator++() {
            node = node->next;
            return *this;
        }

        ConstIterator operator++(int) {
            ConstIterator previous = *this;
            ++*this;
            return previous;
        }

        bool operator==(const ConstIterator& other) const = default;

    private:
        friend class SinglyLinkedList;
        explicit ConstIterator(const Node* node) : node(node) {}

        const Node* node = nullptr;
    };

    using value_type = T;
    using size_type = std::size_t;
    using const_iterator = ConstIterator;
    using iterator = const_iterator;

    SinglyLinkedList() = default;
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    ~SinglyLinkedList() {
        while (head != nullptr) {
            Node* node = head;
            head = head->next;
            NodeTraits::destroy(allocator, node);
            NodeTraits::deallocate(allocator, node, 1);
        }
    }

    void push_back(const T& value) {
        Node* node = NodeTraits::allocate(allocator, 1);
        try {
            NodeTraits::construct(allocator, node, value);
        } catch (...) {
            NodeTraits::deallocate(allocator, node, 1);
            throw;
        }

        if (tail == nullptr) {
            head = node;
        } else {
            tail->next = node;
        }
        tail = node;
        ++count;
    }

    const_iterator begin() const noexcept { return ConstIterator(head); }
    const_iterator end() const noexcept { return ConstIterator(); }
    size_type size() const noexcept { return count; }
    bool empty() const noexcept { return count == 0; }

private:
    NodeAllocator allocator;
    Node* head = nullptr;
    Node* tail = nullptr;
    size_type count = 0;
};
