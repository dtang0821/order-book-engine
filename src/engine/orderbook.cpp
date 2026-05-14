#include "engine/orderbook.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace {

void appendTradeToVector(const Trade& trade, void* context) {
    auto* trades = static_cast<std::vector<Trade>*>(context);
    trades->push_back(trade);
}

} // namespace

OrderBook::OrderBook()
    : buyLadder(maxPriceTicks + 1),
      sellLadder(maxPriceTicks + 1),
      orderPool(orderPoolCapacity),
      bestBidIndex(std::nullopt),
      bestAskIndex(std::nullopt) {
    freeOrderNodes.reserve(orderPoolCapacity);
    for (std::size_t index = 0; index < orderPool.size(); ++index) {
        orderPool[index].poolIndex = index;
        freeOrderNodes.push_back(orderPool.size() - 1 - index);
    }

    orderLocations.reserve(orderPoolCapacity);
}

std::optional<std::size_t> OrderBook::priceToIndex(double price) const {
    if (price < 0.0) {
        return std::nullopt;
    }

    const double rawIndex = price / tickSize;
    const auto index = static_cast<std::size_t>(std::llround(rawIndex));

    if (index > maxPriceTicks) {
        return std::nullopt;
    }

    if (std::fabs(rawIndex - static_cast<double>(index)) > 1e-9) {
        return std::nullopt;
    }

    return index;
}

double OrderBook::indexToPrice(std::size_t index) const {
    return static_cast<double>(index) * tickSize;
}

OrderBook::OrderNode* OrderBook::allocateOrderNode(const Order& order) {
    if (freeOrderNodes.empty()) {
        return nullptr;
    }

    const std::size_t index = freeOrderNodes.back();
    freeOrderNodes.pop_back();

    OrderNode& node = orderPool[index];
    node.order = order;
    node.previous = nullptr;
    node.next = nullptr;
    node.active = true;
    return &node;
}

void OrderBook::releaseOrderNode(OrderNode* node) {
    if (node == nullptr || !node->active) {
        return;
    }

    node->previous = nullptr;
    node->next = nullptr;
    node->active = false;
    freeOrderNodes.push_back(node->poolIndex);
}

void OrderBook::appendOrderNode(PriceLevel& level, OrderNode* node) {
    if (level.tail == nullptr) {
        level.head = node;
        level.tail = node;
    } else {
        node->previous = level.tail;
        level.tail->next = node;
        level.tail = node;
    }
}

void OrderBook::unlinkOrderNode(PriceLevel& level, OrderNode* node) {
    if (node->previous != nullptr) {
        node->previous->next = node->next;
    } else {
        level.head = node->next;
    }

    if (node->next != nullptr) {
        node->next->previous = node->previous;
    } else {
        level.tail = node->previous;
    }

    node->previous = nullptr;
    node->next = nullptr;
}

void OrderBook::addLocation(OrderNode* node, std::size_t priceIndex) {
    orderLocations[node->order.id] =
        OrderLocation{node->order.side, priceIndex, node};
}

void OrderBook::removeLocation(int orderId) {
    orderLocations.erase(orderId);
}

void OrderBook::updateBestBidOnAdd(std::size_t priceIndex) {
    if (!bestBidIndex || priceIndex > *bestBidIndex) {
        bestBidIndex = priceIndex;
    }
}

void OrderBook::updateBestAskOnAdd(std::size_t priceIndex) {
    if (!bestAskIndex || priceIndex < *bestAskIndex) {
        bestAskIndex = priceIndex;
    }
}

void OrderBook::refreshBestBidFrom(std::size_t priceIndex) {
    for (std::size_t index = priceIndex + 1; index-- > 0;) {
        if (!buyLadder[index].empty()) {
            bestBidIndex = index;
            return;
        }

        if (index == 0) {
            break;
        }
    }

    bestBidIndex = std::nullopt;
}

void OrderBook::refreshBestAskFrom(std::size_t priceIndex) {
    for (std::size_t index = priceIndex; index < sellLadder.size(); ++index) {
        if (!sellLadder[index].empty()) {
            bestAskIndex = index;
            return;
        }
    }

    bestAskIndex = std::nullopt;
}

bool OrderBook::canMatch(const Order& incoming,
                         std::size_t restingPriceIndex) const {
    if (incoming.type == OrderType::MARKET) {
        return true;
    }

    const auto incomingPriceIndex = priceToIndex(incoming.price);
    if (!incomingPriceIndex) {
        return false;
    }

    if (incoming.side == Side::BUY) {
        return restingPriceIndex <= *incomingPriceIndex;
    }

    return restingPriceIndex >= *incomingPriceIndex;
}

void OrderBook::addOrder(const Order& order) {
    if (order.quantity <= 0) {
        return;
    }

    const auto priceIndex = priceToIndex(order.price);
    if (!priceIndex) {
        return;
    }

    OrderNode* node = allocateOrderNode(order);
    if (node == nullptr) {
        return;
    }

    if (order.side == Side::BUY) {
        auto& level = buyLadder[*priceIndex];
        appendOrderNode(level, node);
        level.totalQuantity += order.quantity;
        addLocation(node, *priceIndex);
        updateBestBidOnAdd(*priceIndex);
    } else {
        auto& level = sellLadder[*priceIndex];
        appendOrderNode(level, node);
        level.totalQuantity += order.quantity;
        addLocation(node, *priceIndex);
        updateBestAskOnAdd(*priceIndex);
    }
}

std::vector<Trade> OrderBook::match(const Order& order) {
    std::vector<Trade> trades;
    trades.reserve(8);
    match(order, appendTradeToVector, &trades);
    return trades;
}

std::size_t OrderBook::match(const Order& order,
                             TradeCallback tradeCallback,
                             void* context) {
    std::size_t tradeCount = 0;

    if (order.quantity <= 0) {
        return tradeCount;
    }

    if (order.type == OrderType::LIMIT && !priceToIndex(order.price)) {
        return tradeCount;
    }

    Order remaining = order;

    if (remaining.side == Side::BUY) {
        while (remaining.quantity > 0 && bestAskIndex) {
            const std::size_t askIndex = *bestAskIndex;
            if (!canMatch(remaining, askIndex)) {
                break;
            }

            auto& level = sellLadder[askIndex];
            while (remaining.quantity > 0 && !level.empty()) {
                OrderNode* restingNode = level.head;
                Order& restingSell = restingNode->order;
                const int executionQuantity =
                    std::min(remaining.quantity, restingSell.quantity);

                Trade trade(remaining.id,
                            restingSell.id,
                            restingSell.price,
                            executionQuantity,
                            remaining.timestamp);

                if (tradeCallback != nullptr) {
                    tradeCallback(trade, context);
                }
                ++tradeCount;

                remaining.quantity -= executionQuantity;
                restingSell.quantity -= executionQuantity;
                level.totalQuantity -= executionQuantity;

                if (restingSell.quantity == 0) {
                    removeLocation(restingSell.id);
                    unlinkOrderNode(level, restingNode);
                    releaseOrderNode(restingNode);
                }
            }

            if (level.empty()) {
                refreshBestAskFrom(askIndex + 1);
            }
        }
    } else {
        while (remaining.quantity > 0 && bestBidIndex) {
            const std::size_t bidIndex = *bestBidIndex;
            if (!canMatch(remaining, bidIndex)) {
                break;
            }

            auto& level = buyLadder[bidIndex];
            while (remaining.quantity > 0 && !level.empty()) {
                OrderNode* restingNode = level.head;
                Order& restingBuy = restingNode->order;
                const int executionQuantity =
                    std::min(remaining.quantity, restingBuy.quantity);

                Trade trade(restingBuy.id,
                            remaining.id,
                            restingBuy.price,
                            executionQuantity,
                            remaining.timestamp);

                if (tradeCallback != nullptr) {
                    tradeCallback(trade, context);
                }
                ++tradeCount;

                remaining.quantity -= executionQuantity;
                restingBuy.quantity -= executionQuantity;
                level.totalQuantity -= executionQuantity;

                if (restingBuy.quantity == 0) {
                    removeLocation(restingBuy.id);
                    unlinkOrderNode(level, restingNode);
                    releaseOrderNode(restingNode);
                }
            }

            if (level.empty()) {
                if (bidIndex == 0) {
                    bestBidIndex = std::nullopt;
                } else {
                    refreshBestBidFrom(bidIndex - 1);
                }
            }
        }
    }

    if (remaining.quantity > 0 && remaining.type == OrderType::LIMIT) {
        addOrder(remaining);
    }

    return tradeCount;
}

void OrderBook::cancelOrder(int orderId) {
    const auto location = orderLocations.find(orderId);
    if (location == orderLocations.end()) {
        return;
    }

    const Side side = location->second.side;
    const std::size_t priceIndex = location->second.priceIndex;
    OrderNode* node = location->second.node;

    if (side == Side::BUY) {
        auto& level = buyLadder[priceIndex];
        level.totalQuantity -= node->order.quantity;
        unlinkOrderNode(level, node);
        removeLocation(orderId);
        releaseOrderNode(node);

        if (level.empty() && bestBidIndex && *bestBidIndex == priceIndex) {
            if (priceIndex == 0) {
                bestBidIndex = std::nullopt;
            } else {
                refreshBestBidFrom(priceIndex - 1);
            }
        }
    } else {
        auto& level = sellLadder[priceIndex];
        level.totalQuantity -= node->order.quantity;
        unlinkOrderNode(level, node);
        removeLocation(orderId);
        releaseOrderNode(node);

        if (level.empty() && bestAskIndex && *bestAskIndex == priceIndex) {
            refreshBestAskFrom(priceIndex + 1);
        }
    }
}

std::optional<double> OrderBook::bestBid() const {
    if (!bestBidIndex) {
        return std::nullopt;
    }

    return indexToPrice(*bestBidIndex);
}

std::optional<double> OrderBook::bestAsk() const {
    if (!bestAskIndex) {
        return std::nullopt;
    }

    return indexToPrice(*bestAskIndex);
}

void OrderBook::printOrderBook() const {
    std::cout << "SELL:\n";
    for (std::size_t index = 0; index < sellLadder.size(); ++index) {
        const auto& level = sellLadder[index];
        if (!level.empty()) {
            std::cout << indexToPrice(index) << " -> "
                      << level.totalQuantity << '\n';
        }
    }

    std::cout << "\nBUY:\n";
    for (std::size_t index = buyLadder.size(); index-- > 0;) {
        const auto& level = buyLadder[index];
        if (!level.empty()) {
            std::cout << indexToPrice(index) << " -> "
                      << level.totalQuantity << '\n';
        }

        if (index == 0) {
            break;
        }
    }
}
