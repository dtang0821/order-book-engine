#include<map>
#include<vector>
#include<deque>
#include "../models/order.hpp"
#include "../models/trade.hpp"
class OrderBook{
    private:
        std::map<double,
            std::deque<Order>, std::greater<double>> buyBook;
        std::map<double, std::deque<Order>> sellBook;
    
    public:
        void addOrder(Order order);
        std::vector<Trade> match(Order order);
        void cancelOrder(int orderId);
};