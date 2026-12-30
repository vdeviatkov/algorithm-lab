#include <algorithm>
#include <data_structures/range_query/fenwick/fenwick.h>

namespace ds::range_query::fenwick {
FenwickTree::FenwickTree(int n) {
    assign(n);
}

FenwickTree::FenwickTree(const std::vector<int64_t>& arr) {
    assign(static_cast<int>(arr.size()));
    // Build in O(n log n). Simple and clear.
    for (int i = 0; i < n_; ++i) {
        add(i, arr[i]);
    }
}

int FenwickTree::size() const {
    return n_;
}

void FenwickTree::assign(int n) {
    n_ = std::max(0, n);
    tree_.assign(static_cast<size_t>(n_), 0);
}

void FenwickTree::add(int idx, int64_t delta) {
    if (idx < 0 || idx >= n_) {
        return;
    }

    for (int i = idx; i < n_; i |= (i + 1)) {
        tree_[static_cast<size_t>(i)] += delta;
    }
}

int64_t FenwickTree::prefix_sum(int r) const {
    if (n_ <= 0) {
        return 0;
    }
    if (r < 0) {
        return 0;
    }
    r = std::min(r, n_ - 1);

    int64_t res = 0;
    for (int i = r; i >= 0; i = (i & (i + 1)) - 1) {
        res += tree_[static_cast<size_t>(i)];
    }
    return res;
}

int64_t FenwickTree::range_sum(int l, int r) const {
    if (l > r) {
        return 0;
    }
    if (n_ <= 0) {
        return 0;
    }

    // Clamp to valid domain; if completely outside, return 0.
    if (r < 0 || l >= n_) {
        return 0;
    }
    l = std::max(l, 0);
    r = std::min(r, n_ - 1);
    if (l > r) {
        return 0;
    }

    return prefix_sum(r) - prefix_sum(l - 1);
}

DualFenwickTree::DualFenwickTree(int n) : b1_(n), b2_(n) {}

DualFenwickTree::DualFenwickTree(const std::vector<int64_t>& arr)
    : DualFenwickTree(static_cast<int>(arr.size())) {
    for (int i = 0; i < size(); ++i) {
        add_difference(i, arr[i] - (i == 0 ? 0 : arr[i - 1]));
    }
}

int DualFenwickTree::size() const {
    return b1_.size();
}

void DualFenwickTree::assign(int n) {
    b1_.assign(n);
    b2_.assign(n);
}

void DualFenwickTree::add_difference(int i, int64_t delta) {
    b1_.add(i, delta);
    b2_.add(i, i * delta);
}

void DualFenwickTree::range_add(int l, int r, int64_t delta) {
    l = std::max(l, 0);
    r = std::min(r, size() - 1);
    if (l > r) {
        return;
    }

    add_difference(l, delta);
    if (r + 1 < size()) {
        add_difference(r + 1, -delta);
    }
}

int64_t DualFenwickTree::prefix_sum(int r) const {
    r = std::min(r, size() - 1);
    if (r < 0) {
        return 0;
    }
    // D[i] contributes to every element from i through r.
    return (r + 1) * b1_.prefix_sum(r) - b2_.prefix_sum(r);
}

int64_t DualFenwickTree::range_sum(int l, int r) const {
    l = std::max(l, 0);
    if (l > r || l >= size()) {
        return 0;
    }
    return prefix_sum(r) - prefix_sum(l - 1);
}

} // namespace ds::range_query::fenwick
