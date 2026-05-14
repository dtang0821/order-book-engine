#pragma once

#include "matchingengine.hpp"
#include "../logging/eventlogger.hpp"
#include "../queue/lockfreequeue.hpp"

#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

struct MarketDataUpdate {
    std::optional<double> bestBid;
    std::optional<double> bestAsk;
    std::optional<Trade> trade;
};

class EngineRunner {
    public:
        using MarketDataHandler = std::function<void(const MarketDataUpdate&)>;

        explicit EngineRunner(std::string eventLogPath = "");
        ~EngineRunner();

        EngineRunner(const EngineRunner&) = delete;
        EngineRunner& operator=(const EngineRunner&) = delete;

        void start();
        void stop();
        bool submitOrder(const Order& order);
        void setMarketDataHandler(MarketDataHandler handler);

    private:
        void run();
        static void handleTrade(const Trade& trade, void* context);
        void onTrade(const Trade& trade);
        void publishMarketData(const std::optional<Trade>& trade);

        LockFreeQueue<Order> queue;
        MatchingEngine engine;
        std::unique_ptr<EventLogger> eventLogger;
        MarketDataHandler marketDataHandler;
        std::atomic<bool> running;
        std::thread matchingThread;
};
