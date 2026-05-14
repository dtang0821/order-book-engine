#include "queue/lockfreequeue.hpp"

#include <chrono>
#include <iostream>
#include <thread>

int main() {
    constexpr int messageCount = 1000000;

    LockFreeQueue<int, 1 << 16> queue;
    int consumed = 0;

    const auto start = std::chrono::high_resolution_clock::now();

    std::thread consumer([&] {
        int value = 0;
        while (consumed < messageCount) {
            if (queue.pop(value)) {
                ++consumed;
            } else {
                std::this_thread::yield();
            }
        }
    });

    for (int value = 0; value < messageCount;) {
        if (queue.push(value)) {
            ++value;
        } else {
            std::this_thread::yield();
        }
    }

    consumer.join();

    const auto end = std::chrono::high_resolution_clock::now();
    const auto elapsedNs =
        std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();

    const double seconds = static_cast<double>(elapsedNs) / 1'000'000'000.0;
    const double messagesPerSecond = static_cast<double>(messageCount) / seconds;

    std::cout << "Messages transferred: " << messageCount << '\n';
    std::cout << "Throughput: " << messagesPerSecond << " messages/sec\n";

    return 0;
}
