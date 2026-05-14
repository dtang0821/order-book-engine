#include "engine/enginerunner.hpp"

#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

int main() {
    EngineRunner runner("phase3_events.log");
    std::mutex outputMutex;
    std::atomic<int> updates{0};

    runner.setMarketDataHandler([&](const MarketDataUpdate& update) {
        std::lock_guard<std::mutex> lock(outputMutex);
        ++updates;

        if (update.trade) {
            std::cout << "TRADE buyOrderId=" << update.trade->buyOrderId
                      << " sellOrderId=" << update.trade->sellOrderId
                      << " price=" << update.trade->executionPrice
                      << " quantity=" << update.trade->quantity
                      << " timestamp=" << update.trade->timestamp << '\n';
        }

        std::cout << "BBO bid=";
        if (update.bestBid) {
            std::cout << *update.bestBid;
        } else {
            std::cout << "NA";
        }

        std::cout << " ask=";
        if (update.bestAsk) {
            std::cout << *update.bestAsk;
        } else {
            std::cout << "NA";
        }
        std::cout << '\n';
    });

    runner.start();

    std::thread gatewayProducer([&] {
        runner.submitOrder(Order(1, "AAPL", Side::SELL, OrderType::LIMIT, 100.0, 5, 1));
        runner.submitOrder(Order(2, "AAPL", Side::SELL, OrderType::LIMIT, 101.0, 5, 2));
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        runner.submitOrder(Order(3, "AAPL", Side::BUY, OrderType::LIMIT, 100.0, 7, 3));
        runner.submitOrder(Order(4, "AAPL", Side::BUY, OrderType::MARKET, 0.0, 3, 4));
    });

    gatewayProducer.join();
    runner.stop();

    std::cout << "Market data updates: " << updates.load() << '\n';

    return 0;
}
