#pragma once

#include "../models/order.hpp"

#include <string>
#include <vector>

class ReplayEngine {
    public:
        std::vector<Order> loadOrders(const std::string& filePath) const;
};
