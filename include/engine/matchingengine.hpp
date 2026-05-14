#pragma once

#include "orderbook.hpp"

#include <optional>

class MatchingEngine {
    private:
        OrderBook orderBook;
    public:
        std::vector<Trade> process(const Order& order);
        std::size_t process(const Order& order,
                            OrderBook::TradeCallback tradeCallback,
                            void* context);
        void cancelOrder(int orderId);
        std::optional<double> bestBid() const;
        std::optional<double> bestAsk() const;
        void printOrderBook() const;
};
