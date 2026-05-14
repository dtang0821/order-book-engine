#include "logging/replayengine.hpp"

#include <fstream>
#include <sstream>

namespace {

Side parseSide(const std::string& value) {
    return value == "BUY" ? Side::BUY : Side::SELL;
}

OrderType parseType(const std::string& value) {
    return value == "MARKET" ? OrderType::MARKET : OrderType::LIMIT;
}

} // namespace

std::vector<Order> ReplayEngine::loadOrders(const std::string& filePath) const {
    std::ifstream input(filePath);
    std::vector<Order> orders;

    std::string line;
    while (std::getline(input, line)) {
        std::istringstream stream(line);

        std::string eventType;
        stream >> eventType;
        if (eventType != "ORDER") {
            continue;
        }

        int id = 0;
        std::string side;
        std::string type;
        std::string symbol;
        double price = 0.0;
        int quantity = 0;
        long timestamp = 0;

        stream >> id >> side >> type >> symbol >> price >> quantity >> timestamp;
        if (!stream.fail()) {
            orders.emplace_back(id,
                                symbol,
                                parseSide(side),
                                parseType(type),
                                price,
                                quantity,
                                timestamp);
        }
    }

    return orders;
}
