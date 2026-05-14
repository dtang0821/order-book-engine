#pragma once

#include "../models/order.hpp"
#include "../models/trade.hpp"

#include <fstream>
#include <mutex>
#include <string>

class EventLogger {
    private:
        std::ofstream output;
        std::mutex mutex;

    public:
        explicit EventLogger(const std::string& filePath);

        bool isOpen() const;
        void logOrder(const Order& order);
        void logTrade(const Trade& trade);
};
