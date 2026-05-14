#pragma once

#include <vector>

#include "../models/trade.hpp"
#include "../models/order.hpp"
#include "orderbook.hpp"

class OrderMatcher {
    public:
        std::vector<Trade>
        match(const Order& incoming, OrderBook& book);
};
