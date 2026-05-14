#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include <utility>

// Bounded single-producer/single-consumer ring buffer.
//
// One producer thread may call push/close, and one consumer thread may call pop.
// This is intentionally not MPSC/MPMC yet; keeping that contract explicit avoids
// hidden contention while preserving the queue interface for the next upgrade.
template<typename T, std::size_t Capacity = 65536>
class LockFreeQueue {
    static_assert(Capacity >= 2, "Ring buffer capacity must be at least 2");

    private:
        static constexpr std::size_t cacheLineSize = 64;

        std::unique_ptr<std::array<T, Capacity>> buffer;
        alignas(cacheLineSize) std::atomic<std::size_t> head;
        alignas(cacheLineSize) std::atomic<std::size_t> tail;
        alignas(cacheLineSize) std::atomic<bool> closed;

        static std::size_t next(std::size_t index) {
            return (index + 1) % Capacity;
        }

    public:
        LockFreeQueue()
            : buffer(std::make_unique<std::array<T, Capacity>>()),
              head(0),
              tail(0),
              closed(false) {}

        bool push(T item) {
            if (closed.load(std::memory_order_acquire)) {
                return false;
            }

            const std::size_t currentTail = tail.load(std::memory_order_relaxed);
            const std::size_t nextTail = next(currentTail);

            if (nextTail == head.load(std::memory_order_acquire)) {
                return false;
            }

            (*buffer)[currentTail] = std::move(item);
            tail.store(nextTail, std::memory_order_release);
            return true;
        }

        bool pop(T& item) {
            const std::size_t currentHead = head.load(std::memory_order_relaxed);

            if (currentHead == tail.load(std::memory_order_acquire)) {
                return false;
            }

            item = std::move((*buffer)[currentHead]);
            head.store(next(currentHead), std::memory_order_release);
            return true;
        }

        bool empty() const {
            return head.load(std::memory_order_acquire) ==
                   tail.load(std::memory_order_acquire);
        }

        bool isClosed() const {
            return closed.load(std::memory_order_acquire);
        }

        void close() {
            closed.store(true, std::memory_order_release);
        }
};
