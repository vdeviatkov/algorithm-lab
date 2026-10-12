#include <data_structures/heaps/binary_heap.h>
#include <data_structures/heaps/fibonacci_heap.h>
#include <data_structures/heaps/pairing_heap.h>
#include <functional>
#include <gtest/gtest.h>
#include <map>
#include <memory>
#include <queue>
#include <random>
#include <vector>

using namespace ds::heaps;

template <typename Heap> class HeapTest : public testing::Test {};
using HeapTypes = testing::Types<BinaryHeap<int>, PairingHeap<int>, FibonacciHeap<int>>;
TYPED_TEST_SUITE(HeapTest, HeapTypes);

TYPED_TEST(HeapTest, EmptyAndReuse) {
    TypeParam heap;
    EXPECT_TRUE(heap.empty());
    EXPECT_EQ(heap.size(), 0u);
    EXPECT_THROW(heap.top(), std::out_of_range);
    EXPECT_THROW(heap.pop(), std::out_of_range);
    heap.push(3);
    heap.push(3);
    heap.push(-2);
    EXPECT_EQ(heap.top(), -2);
    heap.clear();
    EXPECT_TRUE(heap.empty());
    heap.push(7);
    EXPECT_EQ(heap.top(), 7);
    heap.pop();
    EXPECT_TRUE(heap.empty());
}

TYPED_TEST(HeapTest, RandomizedAgainstStandardQueue) {
    TypeParam heap;
    std::priority_queue<int, std::vector<int>, std::greater<int>> reference;
    std::mt19937 random(42);
    for (int i = 0; i < 20000; ++i) {
        if (reference.empty() || random() % 3 != 0) {
            const int value = static_cast<int>(random() % 1000) - 500;
            heap.push(value);
            reference.push(value);
        } else {
            ASSERT_EQ(heap.top(), reference.top());
            heap.pop();
            reference.pop();
        }
        ASSERT_EQ(heap.size(), reference.size());
        if (!reference.empty())
            ASSERT_EQ(heap.top(), reference.top());
    }
    while (!reference.empty()) {
        ASSERT_EQ(heap.top(), reference.top());
        heap.pop();
        reference.pop();
    }
    EXPECT_TRUE(heap.empty());
}

TEST(BinaryHeap, LinearConstructionAndCopy) {
    BinaryHeap<int> heap(std::vector<int>{9, -1, 4, 4, 0, 11});
    auto copy = heap;
    for (int expected : {-1, 0, 4, 4, 9, 11}) {
        ASSERT_EQ(heap.top(), expected);
        heap.pop();
    }
    EXPECT_EQ(copy.size(), 6u);
    EXPECT_EQ(copy.top(), -1);
    BinaryHeap<int> empty(std::vector<int>{});
    EXPECT_TRUE(empty.empty());
}

template <typename Heap> class MeldableHeapTest : public testing::Test {};
using MeldableTypes = testing::Types<PairingHeap<int>, FibonacciHeap<int>>;
TYPED_TEST_SUITE(MeldableHeapTest, MeldableTypes);

TYPED_TEST(MeldableHeapTest, MeldAndMovePreserveHandles) {
    TypeParam first, second;
    first.push(5);
    auto handle = second.push(10);
    second.push(2);
    first.meld(second);
    EXPECT_TRUE(second.empty());
    EXPECT_EQ(first.size(), 3u);
    first.meld(first);
    first.decrease_key(handle, -1);
    TypeParam moved(std::move(first));
    EXPECT_TRUE(first.empty());
    moved.decrease_key(handle, -3);
    TypeParam assigned;
    assigned.push(100);
    assigned = std::move(moved);
    EXPECT_TRUE(moved.empty());
    assigned.decrease_key(handle, -4);
    for (int expected : {-4, 2, 5}) {
        ASSERT_EQ(assigned.top(), expected);
        assigned.pop();
    }
    second.push(8);
    assigned.meld(second);
    EXPECT_EQ(assigned.top(), 8);
    EXPECT_THROW(assigned.decrease_key(nullptr, 0), std::invalid_argument);
    auto live = assigned.push(9);
    EXPECT_THROW(assigned.decrease_key(live, 10), std::invalid_argument);
    assigned.decrease_key(live, 9);
    EXPECT_EQ(assigned.top(), 8);
}

TYPED_TEST(MeldableHeapTest, RandomizedDecreaseKeyAfterConsolidation) {
    TypeParam heap;
    std::map<int, typename TypeParam::Handle> live;
    std::mt19937 random(123);
    int next_high = 10000;
    int next_low = -1;
    for (int i = 0; i < 2049; ++i) {
        live.emplace(next_high, heap.push(next_high));
        ++next_high;
    }
    // Forces consolidation before any decrease-key, including cuts of internal nodes.
    live.erase(heap.top());
    heap.pop();
    for (int i = 0; i < 15000; ++i) {
        unsigned operation = random() % 4;
        if (live.empty() || operation == 0) {
            live.emplace(next_high, heap.push(next_high));
            ++next_high;
        } else if (operation <= 2) {
            auto entry = live.begin();
            std::advance(entry, random() % live.size());
            auto handle = entry->second;
            live.erase(entry);
            heap.decrease_key(handle, next_low);
            live.emplace(next_low--, handle);
        } else {
            ASSERT_EQ(heap.top(), live.begin()->first);
            heap.pop();
            live.erase(live.begin());
        }
        ASSERT_EQ(heap.size(), live.size());
        if (!live.empty())
            ASSERT_EQ(heap.top(), live.begin()->first);
    }
    while (!live.empty()) {
        ASSERT_EQ(heap.top(), live.begin()->first);
        heap.pop();
        live.erase(live.begin());
    }
}

TYPED_TEST(MeldableHeapTest, DeepTreeCleanup) {
    TypeParam heap;
    for (int i = 100000; i >= 0; --i)
        heap.push(i);
    heap.clear();
    EXPECT_TRUE(heap.empty());
}

struct PointerOrder {
    bool operator()(const std::unique_ptr<int>& a, const std::unique_ptr<int>& b) const {
        return *a > *b;
    }
};

template <typename Heap> void check_custom_order() {
    Heap heap;
    heap.push(std::make_unique<int>(1));
    heap.push(std::make_unique<int>(7));
    heap.push(std::make_unique<int>(3));
    for (int expected : {7, 3, 1}) {
        ASSERT_EQ(*heap.top(), expected);
        heap.pop();
    }
}

TEST(Heaps, CustomComparatorAndMoveOnlyValues) {
    check_custom_order<BinaryHeap<std::unique_ptr<int>, PointerOrder>>();
    check_custom_order<PairingHeap<std::unique_ptr<int>, PointerOrder>>();
    check_custom_order<FibonacciHeap<std::unique_ptr<int>, PointerOrder>>();
}

TEST(Heaps, DecreaseKeyUsesComparatorPriority) {
    PairingHeap<int, std::greater<int>> pairing;
    auto p = pairing.push(1);
    pairing.push(5);
    pairing.decrease_key(p, 10);
    EXPECT_EQ(pairing.top(), 10);
    EXPECT_THROW(pairing.decrease_key(p, 0), std::invalid_argument);
    FibonacciHeap<int, std::greater<int>> fibonacci;
    auto f = fibonacci.push(1);
    fibonacci.push(5);
    fibonacci.decrease_key(f, 10);
    EXPECT_EQ(fibonacci.top(), 10);
    EXPECT_THROW(fibonacci.decrease_key(f, 0), std::invalid_argument);
}
