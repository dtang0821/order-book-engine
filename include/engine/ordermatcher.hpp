#include <vector>
#include "..\models\trade.hpp"
#include "..\models\order.hpp"
#include "orderbook.hpp"
class OrderMatcher {
    public:
        std::vector<Trade>
        match(Order incoming, OrderBook& book);
};