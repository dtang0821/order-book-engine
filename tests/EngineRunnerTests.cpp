#include "engine/enginerunner.hpp"
#include "logging/replayengine.hpp"

#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <string>

int main() {
    const std::string logPath = "engine_runner_test.log";
    std::remove(logPath.c_str());

    std::mutex mutex;
    std::condition_variable condition;
    int updates = 0;
    int trades = 0;

    EngineRunner runner(logPath);
    runner.setMarketDataHandler([&](const MarketDataUpdate& update) {
        {
            std::lock_guard<std::mutex> lock(mutex);
            ++updates;
            if (update.trade) {
                ++trades;
            }
        }
        condition.notify_one();
    });

    runner.start();
    assert(runner.submitOrder(Order(1, "AAPL", Side::SELL, OrderType::LIMIT, 100.0, 5, 1)));
    assert(runner.submitOrder(Order(2, "AAPL", Side::BUY, OrderType::LIMIT, 100.0, 2, 2)));
    assert(runner.submitOrder(Order(3, "AAPL", Side::BUY, OrderType::MARKET, 0.0, 3, 3)));

    {
        std::unique_lock<std::mutex> lock(mutex);
        const bool completed = condition.wait_for(lock, std::chrono::seconds(5), [&] {
            return trades == 2;
        });
        assert(completed);
    }

    runner.stop();

    assert(trades == 2);
    assert(updates >= 3);

    ReplayEngine replay;
    const auto replayedOrders = replay.loadOrders(logPath);
    assert(replayedOrders.size() == 3);
    assert(replayedOrders[0].id == 1);
    assert(replayedOrders[1].id == 2);
    assert(replayedOrders[2].type == OrderType::MARKET);

    std::remove(logPath.c_str());
    return 0;
}
