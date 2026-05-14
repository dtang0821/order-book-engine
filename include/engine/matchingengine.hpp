#include "orderbook.hpp"
class MatchingEngine {
    private:
        OrderBook orderBook;
    public:
        void process(Order order);
};