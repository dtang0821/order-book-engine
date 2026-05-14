#include <deque>
#include "order.hpp"
class OrderBookLevel {
    public:
        double price;
        std::deque<Order> orders;
};