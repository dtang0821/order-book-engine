#include "engine/enginerunner.hpp"

#include <thread>
#include <utility>

EngineRunner::EngineRunner(std::string eventLogPath)
    : eventLogger(eventLogPath.empty()
                      ? nullptr
                      : std::make_unique<EventLogger>(eventLogPath)),
      running(false) {}

EngineRunner::~EngineRunner() {
    stop();
}

void EngineRunner::start() {
    bool expected = false;
    if (!running.compare_exchange_strong(expected, true)) {
        return;
    }

    matchingThread = std::thread(&EngineRunner::run, this);
}

void EngineRunner::stop() {
    bool expected = true;
    if (!running.compare_exchange_strong(expected, false)) {
        return;
    }

    queue.close();
    if (matchingThread.joinable()) {
        matchingThread.join();
    }
}

bool EngineRunner::submitOrder(const Order& order) {
    return queue.push(order);
}

void EngineRunner::setMarketDataHandler(MarketDataHandler handler) {
    marketDataHandler = std::move(handler);
}

void EngineRunner::run() {
    Order order;
    while (running.load(std::memory_order_acquire) || !queue.empty()) {
        if (!queue.pop(order)) {
            std::this_thread::yield();
            continue;
        }

        if (eventLogger) {
            eventLogger->logOrder(order);
        }

        engine.process(order, &EngineRunner::handleTrade, this);
        publishMarketData(std::nullopt);
    }
}

void EngineRunner::handleTrade(const Trade& trade, void* context) {
    auto* runner = static_cast<EngineRunner*>(context);
    runner->onTrade(trade);
}

void EngineRunner::onTrade(const Trade& trade) {
    if (eventLogger) {
        eventLogger->logTrade(trade);
    }

    publishMarketData(trade);
}

void EngineRunner::publishMarketData(const std::optional<Trade>& trade) {
    if (!marketDataHandler) {
        return;
    }

    MarketDataUpdate update;
    update.bestBid = engine.bestBid();
    update.bestAsk = engine.bestAsk();
    update.trade = trade;
    marketDataHandler(update);
}
