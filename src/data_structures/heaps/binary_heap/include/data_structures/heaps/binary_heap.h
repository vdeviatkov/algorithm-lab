#pragma once

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds::heaps {

// Compare(a, b) means a has higher priority than b (a min-heap by default).
template <typename T, typename Compare = std::less<T>> class BinaryHeap {
  public:
    explicit BinaryHeap(Compare compare = Compare{}) : compare_(std::move(compare)) {}

    // Bottom-up heap construction takes O(n).
    explicit BinaryHeap(std::vector<T> values, Compare compare = Compare{})
        : values_(std::move(values)), compare_(std::move(compare)) {
        for (std::size_t i = size() / 2; i > 0; --i)
            sift_down(i - 1);
    }

    [[nodiscard]] bool empty() const { return values_.empty(); }
    [[nodiscard]] std::size_t size() const { return values_.size(); }
    const T& top() const {
        if (empty())
            throw std::out_of_range("BinaryHeap::top on empty heap");
        return values_.front();
    }
    void push(T value) {
        values_.push_back(std::move(value));
        std::size_t i = size() - 1;
        while (i > 0) {
            const auto parent = (i - 1) / 2;
            if (!compare_(values_[i], values_[parent]))
                break;
            std::swap(values_[i], values_[parent]);
            i = parent;
        }
    }
    void pop() {
        if (empty())
            throw std::out_of_range("BinaryHeap::pop on empty heap");
        if (size() > 1)
            std::swap(values_.front(), values_.back());
        values_.pop_back();
        if (!empty())
            sift_down(0);
    }
    void clear() { values_.clear(); }

  private:
    std::vector<T> values_;
    Compare compare_;

    void sift_down(std::size_t i) {
        while (i < size() / 2) {
            auto child = 2 * i + 1;
            if (child + 1 < size() && compare_(values_[child + 1], values_[child]))
                ++child;
            if (!compare_(values_[child], values_[i]))
                break;
            std::swap(values_[i], values_[child]);
            i = child;
        }
    }
};

} // namespace ds::heaps
