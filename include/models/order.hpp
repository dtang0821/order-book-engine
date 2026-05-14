#include <string>
enum class Side{
    BUY,
    SELL
};

enum class OrderType{
    LIMIT,
    MARKET
};

class Order{
    public:
        int id;
        std::string symbol;
        Side side;
        OrderType type;
        double price;
        int quantity;
        long timestamp;
};