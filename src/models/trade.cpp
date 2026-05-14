#include "models/trade.hpp"

Trade::Trade()
    : buyOrderId(0),
      sellOrderId(0),
      executionPrice(0.0),
      quantity(0),
      timestamp(0) {}

Trade::Trade(int buyOrderId,
             int sellOrderId,
             double executionPrice,
             int quantity,
             long timestamp)
    : buyOrderId(buyOrderId),
      sellOrderId(sellOrderId),
      executionPrice(executionPrice),
      quantity(quantity),
      timestamp(timestamp) {}
