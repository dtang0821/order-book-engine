#include "logging/eventlogger.hpp"

namespace {

const char* sideToString(Side side) {
    return side == Side::BUY ? "BUY" : "SELL";
}

const char* typeToString(OrderType type) {
    return type == OrderType::LIMIT ? "LIMIT" : "MARKET";
}

} // namespace

EventLogger::EventLogger(const std::string& filePath)
    : output(filePath, std::ios::app) {}

bool EventLogger::isOpen() const {
    return output.is_open();
}

void EventLogger::logOrder(const Order& order) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!output.is_open()) {
        return;
    }

    output << "ORDER "
           << order.id << ' '
           << sideToString(order.side) << ' '
           << typeToString(order.type) << ' '
           << order.symbol << ' '
           << order.price << ' '
           << order.quantity << ' '
           << order.timestamp << '\n';
    output.flush();
}

void EventLogger::logTrade(const Trade& trade) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!output.is_open()) {
        return;
    }

    output << "TRADE "
           << trade.buyOrderId << ' '
           << trade.sellOrderId << ' '
           << trade.executionPrice << ' '
           << trade.quantity << ' '
           << trade.timestamp << '\n';
    output.flush();
}
