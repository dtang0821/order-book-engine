#include "models/order.hpp"

#include <utility>

Order::Order()
    : id(0),
      symbol(),
      side(Side::BUY),
      type(OrderType::LIMIT),
      price(0.0),
      quantity(0),
      timestamp(0) {}

Order::Order(int id,
             std::string symbol,
             Side side,
             OrderType type,
             double price,
             int quantity,
             long timestamp)
    : id(id),
      symbol(std::move(symbol)),
      side(side),
      type(type),
      price(price),
      quantity(quantity),
      timestamp(timestamp) {}
