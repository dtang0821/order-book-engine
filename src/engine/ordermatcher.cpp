#include "engine/ordermatcher.hpp"

std::vector<Trade> OrderMatcher::match(const Order& incoming, OrderBook& book) {
    return book.match(incoming);
}
