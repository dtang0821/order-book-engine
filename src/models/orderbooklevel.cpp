#include "models/orderbooklevel.hpp"

#include <utility>

OrderBookLevel::OrderBookLevel(double price, std::deque<Order> orders)
    : price(price),
      orders(std::move(orders)) {}
