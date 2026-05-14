#include "queue/lockfreequeue.hpp"

#include <cassert>

int main() {
    LockFreeQueue<int, 4> queue;

    assert(queue.empty());
    assert(queue.push(1));
    assert(queue.push(2));
    assert(queue.push(3));
    assert(!queue.push(4));

    int value = 0;
    assert(queue.pop(value));
    assert(value == 1);
    assert(queue.pop(value));
    assert(value == 2);

    assert(queue.push(4));
    assert(queue.pop(value));
    assert(value == 3);
    assert(queue.pop(value));
    assert(value == 4);
    assert(!queue.pop(value));
    assert(queue.empty());

    queue.close();
    assert(queue.isClosed());
    assert(!queue.push(5));

    return 0;
}
