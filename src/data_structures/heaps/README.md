# Heaps / Priority Queues

Header-only C++23 priority queues in `ds::heaps`. `Compare(a, b)` means that
`a` has higher priority than `b`: `std::less<T>` gives a min-heap and
`std::greater<T>` gives a max-heap. Duplicate values and move-only values are supported.

| Operation | Binary Heap | Pairing Heap | Fibonacci Heap |
|---|---|---|---|
| `top`, `size`, `empty` | O(1) | O(1) | O(1) |
| `push` | O(log n) amortized, O(n) on vector growth | O(1) | O(1) |
| `pop` | O(log n) | O(log n) amortized, O(n) worst case | O(log n) amortized, O(n) worst case |
| `decrease_key` | — | O(1) actual work; amortized analysis is more subtle | O(1) amortized, O(n) worst case |
| `meld` | — | O(1) | O(1) |
| `clear` | O(n) | O(n) | O(n) |

Each heap uses O(n) space. Binary heap construction from a vector is O(n).
Binary heaps use a contiguous array; pairing heaps use two-pass sibling pairing;
Fibonacci heaps use degree consolidation and marked nodes with cascading cuts.

## Shared API

- `push(T value)` inserts a value. Node-based heaps return a `Handle`.
- `top()` returns a const reference to the highest-priority value.
- `pop()` removes the highest-priority value; it returns no value.
- `size()`, `empty()`, and `clear()` inspect or reset the heap.
- `top()` and `pop()` throw `std::out_of_range` on an empty heap.
- Constructors accept an optional comparator instance.

Binary heaps support value copying. Node-based heaps are move-only owners;
move construction/assignment leave the source empty. Cleanup is iterative, so
long chains do not overflow the call stack.

## Handles and melding

For pairing and Fibonacci heaps, `decrease_key(handle, value)` improves priority
according to the comparator (so a max-heap accepts a numerically larger value).
Equal priority is allowed. Null handles and priority decreases throw
`std::invalid_argument`.

A handle must identify a live node owned by the heap receiving the operation.
Foreign and stale handles are precondition violations and are not checked.
Removing a node invalidates its handle; `clear()` and destruction invalidate all
handles. `meld(other)` empties `other` and transfers its handles to the receiver.
Moves also transfer handles; move assignment invalidates handles to the previous
destination contents. Self-meld is a no-op.

The two heaps being melded must have equivalent comparator orderings, including
any comparator state. Comparisons and value moves/assignments during mutations
must not throw; these educational implementations do not provide recovery from
exceptions in those operations. They are not thread-safe.

## Example

```cpp
#include <cassert>
#include <functional>
#include <vector>
#include <data_structures/heaps/binary_heap.h>
#include <data_structures/heaps/fibonacci_heap.h>
#include <data_structures/heaps/pairing_heap.h>

using namespace ds::heaps;

BinaryHeap<int> binary(std::vector<int>{8, 3, 5});
binary.push(1);
assert(binary.top() == 1);
binary.pop();

FibonacciHeap<int> first, second;
auto task = second.push(20);
first.push(7);
first.meld(second);
first.decrease_key(task, 2);
assert(first.top() == 2);

PairingHeap<int, std::greater<int>> maximum;
auto handle = maximum.push(4);
maximum.decrease_key(handle, 9);
assert(maximum.top() == 9);
```

Link CMake targets `data_structures::binary_heap`,
`data_structures::pairing_heap`, and `data_structures::fibonacci_heap`.
