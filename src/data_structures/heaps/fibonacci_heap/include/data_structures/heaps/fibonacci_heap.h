#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>

namespace ds::heaps {

template <typename T, typename Compare = std::less<T>> class FibonacciHeap {
    struct Node {
        T value;
        Node* parent = nullptr;
        Node* child = nullptr;
        Node* left = this;
        Node* right = this;
        std::size_t degree = 0;
        bool marked = false;
        explicit Node(T value) : value(std::move(value)) {}
    };

  public:
    using Handle = Node*;

    explicit FibonacciHeap(Compare compare = Compare{}) : compare_(std::move(compare)) {}
    ~FibonacciHeap() { clear(); }
    FibonacciHeap(const FibonacciHeap&) = delete;
    FibonacciHeap& operator=(const FibonacciHeap&) = delete;
    FibonacciHeap(FibonacciHeap&& other) : compare_(std::move(other.compare_)) {
        minimum_ = std::exchange(other.minimum_, nullptr);
        size_ = std::exchange(other.size_, 0);
    }
    FibonacciHeap& operator=(FibonacciHeap&& other) {
        if (this != &other) {
            clear();
            compare_ = std::move(other.compare_);
            minimum_ = std::exchange(other.minimum_, nullptr);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }

    [[nodiscard]] bool empty() const { return size_ == 0; }
    [[nodiscard]] std::size_t size() const { return size_; }
    const T& top() const {
        if (empty())
            throw std::out_of_range("FibonacciHeap::top on empty heap");
        return minimum_->value;
    }
    Handle push(T value) {
        auto* node = new Node(std::move(value));
        add_root(node);
        ++size_;
        return node;
    }
    void pop() {
        if (empty())
            throw std::out_of_range("FibonacciHeap::pop on empty heap");
        Node* old = minimum_;
        while (old->child) {
            Node* child = old->child;
            old->child = child->right == child ? nullptr : child->right;
            detach(child);
            child->parent = nullptr;
            child->marked = false;
            splice(old, child);
        }
        minimum_ = old->right == old ? nullptr : old->right;
        detach(old);
        delete old;
        --size_;
        if (minimum_)
            consolidate();
    }
    // Handle must be live and belong to this heap. Higher-priority values only.
    void decrease_key(Handle handle, T value) {
        if (!handle)
            throw std::invalid_argument("FibonacciHeap::decrease_key null handle");
        if (compare_(handle->value, value))
            throw std::invalid_argument("FibonacciHeap::decrease_key lowers priority");
        handle->value = std::move(value);
        Node* parent = handle->parent;
        if (parent && compare_(handle->value, parent->value)) {
            cut(handle, parent);
            // The second lost child cuts its parent, continuing toward the root.
            while (parent->parent) {
                if (!parent->marked) {
                    parent->marked = true;
                    break;
                }
                Node* ancestor = parent->parent;
                cut(parent, ancestor);
                parent = ancestor;
            }
        }
        if (compare_(handle->value, minimum_->value))
            minimum_ = handle;
    }
    // Comparators must define the same ordering. Handles transfer to this heap.
    void meld(FibonacciHeap& other) {
        if (this == &other || other.empty())
            return;
        if (!minimum_) {
            minimum_ = other.minimum_;
        } else {
            const bool other_first = compare_(other.minimum_->value, minimum_->value);
            splice(minimum_, other.minimum_);
            if (other_first)
                minimum_ = other.minimum_;
        }
        size_ += other.size_;
        other.minimum_ = nullptr;
        other.size_ = 0;
    }
    void clear() {
        // Flatten rings as we go: O(n), no recursion or auxiliary allocation.
        while (minimum_) {
            Node* old = minimum_;
            if (old->child)
                splice(old, old->child);
            minimum_ = old->right == old ? nullptr : old->right;
            detach(old);
            delete old;
        }
        size_ = 0;
    }

  private:
    Compare compare_;
    Node* minimum_ = nullptr;
    std::size_t size_ = 0;

    static void detach(Node* node) {
        node->left->right = node->right;
        node->right->left = node->left;
        node->left = node->right = node;
    }
    // Join two disjoint circular lists in O(1).
    static void splice(Node* a, Node* b) {
        Node* a_next = a->right;
        Node* b_last = b->left;
        a->right = b;
        b->left = a;
        b_last->right = a_next;
        a_next->left = b_last;
    }
    void add_root(Node* node) {
        if (!minimum_) {
            minimum_ = node;
        } else {
            splice(minimum_, node);
            if (compare_(node->value, minimum_->value))
                minimum_ = node;
        }
    }
    void cut(Node* node, Node* parent) {
        if (parent->child == node)
            parent->child = node->right == node ? nullptr : node->right;
        detach(node);
        --parent->degree;
        node->parent = nullptr;
        node->marked = false;
        add_root(node);
    }
    void consolidate() {
        // Fibonacci subtree sizes bound the maximum degree by less than twice
        // the number of bits in size_t. Fixed storage avoids allocation during pop.
        std::array<Node*, 2 * std::numeric_limits<std::size_t>::digits + 1> degrees{};
        // Consume roots before rebuilding the ring; no stale root snapshots.
        while (minimum_) {
            Node* node = minimum_;
            minimum_ = node->right == node ? nullptr : node->right;
            detach(node);
            while (true) {
                Node* peer = degrees[node->degree];
                if (!peer)
                    break;
                degrees[node->degree] = nullptr;
                if (compare_(peer->value, node->value))
                    std::swap(node, peer);
                peer->parent = node;
                peer->marked = false;
                if (node->child)
                    splice(node->child, peer);
                else
                    node->child = peer;
                ++node->degree;
            }
            degrees[node->degree] = node;
        }
        for (Node* node : degrees)
            if (node)
                add_root(node);
    }
};

} // namespace ds::heaps
