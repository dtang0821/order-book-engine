#pragma once

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

#include "../models/order.hpp"
#include "../models/trade.hpp"

class OrderBook{
    private:
        static constexpr double tickSize = 0.01;
        static constexpr std::size_t maxPriceTicks = 200000;
        static constexpr std::size_t orderPoolCapacity = 262144;

        struct OrderNode {
            Order order;
            OrderNode* previous = nullptr;
            OrderNode* next = nullptr;
            std::size_t poolIndex = 0;
            bool active = false;
        };

        struct PriceLevel {
            OrderNode* head = nullptr;
            OrderNode* tail = nullptr;
            int totalQuantity = 0;

            bool empty() const {
                return head == nullptr;
            }
        };

        struct OrderLocation {
            Side side;
            std::size_t priceIndex;
            OrderNode* node;
        };

        std::vector<PriceLevel> buyLadder;
        std::vector<PriceLevel> sellLadder;
        std::vector<OrderNode> orderPool;
        std::vector<std::size_t> freeOrderNodes;
        std::unordered_map<int, OrderLocation> orderLocations;
        std::optional<std::size_t> bestBidIndex;
        std::optional<std::size_t> bestAskIndex;

        std::optional<std::size_t> priceToIndex(double price) const;
        double indexToPrice(std::size_t index) const;
        OrderNode* allocateOrderNode(const Order& order);
        void releaseOrderNode(OrderNode* node);
        void appendOrderNode(PriceLevel& level, OrderNode* node);
        void unlinkOrderNode(PriceLevel& level, OrderNode* node);
        void addLocation(OrderNode* node, std::size_t priceIndex);
        void removeLocation(int orderId);
        void updateBestBidOnAdd(std::size_t priceIndex);
        void updateBestAskOnAdd(std::size_t priceIndex);
        void refreshBestBidFrom(std::size_t priceIndex);
        void refreshBestAskFrom(std::size_t priceIndex);
        bool canMatch(const Order& incoming, std::size_t restingPriceIndex) const;
    
    public:
        using TradeCallback = void (*)(const Trade& trade, void* context);

        OrderBook();

        void addOrder(const Order& order);
        std::vector<Trade> match(const Order& order);
        std::size_t match(const Order& order,
                          TradeCallback tradeCallback,
                          void* context);
        void cancelOrder(int orderId);
        std::optional<double> bestBid() const;
        std::optional<double> bestAsk() const;
        void printOrderBook() const;
};
