#pragma once

#include <cstddef>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <utility>

template <typename T, typename Allocator = std::allocator<T>>
class SinglyLinkedList {
    struct Node {
        T value;
        Node* next;
    };

    // аллокатор для значения перенастраивается на тип узла списка
    using NodeAllocator = typename std::allocator_traits<Allocator>::template rebind_alloc<Node>;
    using NodeTraits = std::allocator_traits<NodeAllocator>;

public:
    class Iterator {
    public:
        // эти типы позволяют использовать итератор в стандартных алгоритмах
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        Iterator() = default;
        explicit Iterator(const Node* node) : node_(node) {}

        reference operator*() const { return node_->value; }
        pointer operator->() const { return std::addressof(node_->value); }

        Iterator& operator++() {
            node_ = node_->next;
            return *this;
        }

        Iterator operator++(int) {
            Iterator previous = *this;
            ++*this;
            return previous;
        }

        bool operator==(const Iterator& other) const = default;

    private:
        const Node* node_ = nullptr;
    };

    using value_type = T;
    using size_type = std::size_t;
    using ConstIterator = Iterator;
    using const_iterator = Iterator;
    using iterator = const_iterator;

    SinglyLinkedList() = default;
    ~SinglyLinkedList() { clear(); }

    // узлы переходят вместе с аллокатором, который выделил для них память
    SinglyLinkedList(SinglyLinkedList&& other) noexcept: 
        allocator_(other.allocator_),
        head_(std::exchange(other.head_, nullptr)),
        size_(std::exchange(other.size_, 0)) {}

    SinglyLinkedList& operator=(SinglyLinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            allocator_ = other.allocator_;
            head_ = std::exchange(other.head_, nullptr);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    T& operator[](std::size_t index) { return node_at(index)->value; }
    const T& operator[](std::size_t index) const { return node_at(index)->value; }

    Iterator begin() const noexcept { return Iterator(head_); }
    Iterator end() const noexcept { return Iterator(nullptr); }

    void push_back(const T& value) { insert(size_, value); }
    void push_back(T&& value) { insert(size_, std::move(value)); }

    void insert(std::size_t index, T value) {
        if (index > size_) {
            throw std::out_of_range("insert index");
        }
        if (index == 0) {
            head_ = create_node(std::move(value), head_);
        } else {
            Node* previous = node_at(index - 1);
            previous->next = create_node(std::move(value), previous->next);
        }
        ++size_;
    }

    void erase(std::size_t index) {
        if (index >= size_) {
            throw std::out_of_range("erase index");
        }
        Node* removed = head_;
        if (index == 0) {
            head_ = head_->next;
        } else {
            Node* previous = node_at(index - 1);
            removed = previous->next;
            previous->next = removed->next;
        }
        destroy_node(removed);
        --size_;
    }

private:
    Node* node_at(std::size_t index) const {
        Node* node = head_;
        for (std::size_t position = 0; position < index; ++position) {
            node = node->next;
        }
        return node;
    }

    // вместо new память выделяется и узел создаётся через аллокатор
    Node* create_node(T&& value, Node* next) {
        Node* node = NodeTraits::allocate(allocator_, 1);
        try {
            NodeTraits::construct(allocator_, node, std::move(value), next);
        } catch (...) {
            NodeTraits::deallocate(allocator_, node, 1);
            throw;
        }
        return node;
    }

    // вместо delete узел уничтожается и память возвращается через аллокатор
    void destroy_node(Node* node) noexcept {
        NodeTraits::destroy(allocator_, node);
        NodeTraits::deallocate(allocator_, node, 1);
    }

    void clear() noexcept {
        while (head_ != nullptr) {
            Node* removed = head_;
            head_ = head_->next;
            destroy_node(removed);
        }
        size_ = 0;
    }

    NodeAllocator allocator_;
    Node* head_ = nullptr;
    std::size_t size_ = 0;
};
