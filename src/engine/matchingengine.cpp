#include "engine/matchingengine.hpp"

std::vector<Trade> MatchingEngine::process(const Order& order) {
    return orderBook.match(order);
}

std::size_t MatchingEngine::process(const Order& order,
                                    OrderBook::TradeCallback tradeCallback,
                                    void* context) {
    return orderBook.match(order, tradeCallback, context);
}

void MatchingEngine::cancelOrder(int orderId) {
    orderBook.cancelOrder(orderId);
}

std::optional<double> MatchingEngine::bestBid() const {
    return orderBook.bestBid();
}

std::optional<double> MatchingEngine::bestAsk() const {
    return orderBook.bestAsk();
}

void MatchingEngine::printOrderBook() const {
    orderBook.printOrderBook();
}
