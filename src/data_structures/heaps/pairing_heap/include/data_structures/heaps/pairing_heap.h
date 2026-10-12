#pragma once

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>

namespace ds::heaps {

template <typename T, typename Compare = std::less<T>> class PairingHeap {
    struct Node {
        T value;
        Node* child = nullptr;
        Node* next = nullptr;
        Node* previous = nullptr; // Parent for first child, previous sibling otherwise.
        explicit Node(T value) : value(std::move(value)) {}
    };

  public:
    using Handle = Node*;

    explicit PairingHeap(Compare compare = Compare{}) : compare_(std::move(compare)) {}
    ~PairingHeap() { clear(); }
    PairingHeap(const PairingHeap&) = delete;
    PairingHeap& operator=(const PairingHeap&) = delete;
    PairingHeap(PairingHeap&& other) : compare_(std::move(other.compare_)) {
        root_ = std::exchange(other.root_, nullptr);
        size_ = std::exchange(other.size_, 0);
    }
    PairingHeap& operator=(PairingHeap&& other) {
        if (this != &other) {
            clear();
            compare_ = std::move(other.compare_);
            root_ = std::exchange(other.root_, nullptr);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }

    [[nodiscard]] bool empty() const { return size_ == 0; }
    [[nodiscard]] std::size_t size() const { return size_; }
    const T& top() const {
        if (empty())
            throw std::out_of_range("PairingHeap::top on empty heap");
        return root_->value;
    }
    Handle push(T value) {
        auto* node = new Node(std::move(value));
        root_ = link(root_, node);
        ++size_;
        return node;
    }
    void pop() {
        if (empty())
            throw std::out_of_range("PairingHeap::pop on empty heap");
        Node* old = root_;
        Node* children = old->child;
        Node* pairs = nullptr;
        // First pass pairs siblings left to right; reversed list supports the second pass.
        while (children) {
            Node* first = children;
            Node* second = first->next;
            children = second ? second->next : nullptr;
            first->next = first->previous = nullptr;
            if (second)
                second->next = second->previous = nullptr;
            Node* merged = link(first, second);
            merged->next = pairs;
            pairs = merged;
        }
        root_ = nullptr;
        while (pairs) {
            Node* next = pairs->next;
            pairs->next = nullptr;
            root_ = link(pairs, root_);
            pairs = next;
        }
        delete old;
        --size_;
    }
    // Handle must be live and belong to this heap. Higher-priority values only.
    void decrease_key(Handle handle, T value) {
        if (!handle)
            throw std::invalid_argument("PairingHeap::decrease_key null handle");
        if (compare_(handle->value, value))
            throw std::invalid_argument("PairingHeap::decrease_key lowers priority");
        handle->value = std::move(value);
        if (handle == root_)
            return;
        Node* previous = handle->previous;
        if (previous->child == handle)
            previous->child = handle->next;
        else
            previous->next = handle->next;
        if (handle->next)
            handle->next->previous = previous;
        handle->next = handle->previous = nullptr;
        root_ = link(root_, handle);
    }
    // Comparators must define the same ordering. Handles transfer to this heap.
    void meld(PairingHeap& other) {
        if (this == &other)
            return;
        root_ = link(root_, other.root_);
        size_ += other.size_;
        other.root_ = nullptr;
        other.size_ = 0;
    }
    void clear() {
        // Flatten each child list once, avoiding recursion even for deep trees.
        while (root_) {
            Node* old = root_;
            if (old->child) {
                Node* tail = old->child;
                while (tail->next)
                    tail = tail->next;
                tail->next = old->next;
                root_ = old->child;
            } else {
                root_ = old->next;
            }
            delete old;
        }
        size_ = 0;
    }

  private:
    Compare compare_;
    Node* root_ = nullptr;
    std::size_t size_ = 0;

    Node* link(Node* a, Node* b) {
        if (!a)
            return b;
        if (!b)
            return a;
        if (compare_(b->value, a->value))
            std::swap(a, b);
        b->previous = a;
        b->next = a->child;
        if (a->child)
            a->child->previous = b;
        a->child = b;
        return a;
    }
};

} // namespace ds::heaps
