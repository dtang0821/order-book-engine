#pragma once

#include <deque>

#include "order.hpp"

class OrderBookLevel {
    public:
        OrderBookLevel() = default;
        OrderBookLevel(double price, std::deque<Order> orders);

        double price;
        std::deque<Order> orders;
};
