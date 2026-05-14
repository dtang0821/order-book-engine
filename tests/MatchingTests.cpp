#include "engine/matchingengine.hpp"

#include <cassert>
#include <iostream>
#include <vector>

namespace {

Order limitOrder(int id, Side side, double price, int quantity, long timestamp) {
    return Order(id, "AAPL", side, OrderType::LIMIT, price, quantity, timestamp);
}

Order marketOrder(int id, Side side, int quantity, long timestamp) {
    return Order(id, "AAPL", side, OrderType::MARKET, 0.0, quantity, timestamp);
}

void testPartialFillsAndFifoAtSamePrice() {
    MatchingEngine engine;

    assert(engine.process(limitOrder(1, Side::SELL, 100.0, 5, 1)).empty());
    assert(engine.process(limitOrder(2, Side::SELL, 100.0, 5, 2)).empty());

    const auto trades = engine.process(limitOrder(3, Side::BUY, 100.0, 7, 3));

    assert(trades.size() == 2);
    assert(trades[0].sellOrderId == 1);
    assert(trades[0].quantity == 5);
    assert(trades[1].sellOrderId == 2);
    assert(trades[1].quantity == 2);

    const auto cleanupTrade = engine.process(limitOrder(4, Side::BUY, 100.0, 3, 4));
    assert(cleanupTrade.size() == 1);
    assert(cleanupTrade[0].sellOrderId == 2);
    assert(cleanupTrade[0].quantity == 3);
}

void testMultiLevelMatching() {
    MatchingEngine engine;

    engine.process(limitOrder(1, Side::SELL, 99.0, 2, 1));
    engine.process(limitOrder(2, Side::SELL, 100.0, 3, 2));
    engine.process(limitOrder(3, Side::SELL, 101.0, 5, 3));

    const auto trades = engine.process(limitOrder(4, Side::BUY, 100.0, 10, 4));

    assert(trades.size() == 2);
    assert(trades[0].sellOrderId == 1);
    assert(trades[0].executionPrice == 99.0);
    assert(trades[0].quantity == 2);
    assert(trades[1].sellOrderId == 2);
    assert(trades[1].executionPrice == 100.0);
    assert(trades[1].quantity == 3);

    const auto blocked = engine.process(limitOrder(5, Side::BUY, 100.0, 1, 5));
    assert(blocked.empty());
}

void testUnmatchedLimitOrdersPersist() {
    MatchingEngine engine;

    assert(engine.process(limitOrder(1, Side::BUY, 99.0, 4, 1)).empty());
    assert(engine.process(limitOrder(2, Side::SELL, 100.0, 4, 2)).empty());

    const auto buyMatch = engine.process(limitOrder(3, Side::SELL, 99.0, 4, 3));
    assert(buyMatch.size() == 1);
    assert(buyMatch[0].buyOrderId == 1);
    assert(buyMatch[0].quantity == 4);

    const auto sellMatch = engine.process(limitOrder(4, Side::BUY, 100.0, 4, 4));
    assert(sellMatch.size() == 1);
    assert(sellMatch[0].sellOrderId == 2);
    assert(sellMatch[0].quantity == 4);
}

void testMarketOrdersDoNotRest() {
    MatchingEngine engine;

    engine.process(limitOrder(1, Side::SELL, 100.0, 2, 1));
    engine.process(limitOrder(2, Side::SELL, 101.0, 3, 2));

    const auto trades = engine.process(marketOrder(3, Side::BUY, 10, 3));
    assert(trades.size() == 2);
    assert(trades[0].executionPrice == 100.0);
    assert(trades[0].quantity == 2);
    assert(trades[1].executionPrice == 101.0);
    assert(trades[1].quantity == 3);

    const auto noRestingMarket = engine.process(limitOrder(4, Side::SELL, 1.0, 1, 4));
    assert(noRestingMarket.empty());
}

void testCancellationRemovesRestingOrder() {
    MatchingEngine engine;

    engine.process(limitOrder(1, Side::SELL, 100.0, 5, 1));
    engine.cancelOrder(1);

    const auto trades = engine.process(limitOrder(2, Side::BUY, 100.0, 5, 2));
    assert(trades.empty());
}

void testInvalidQuantityIgnored() {
    MatchingEngine engine;

    assert(engine.process(limitOrder(1, Side::SELL, 100.0, 0, 1)).empty());
    const auto trades = engine.process(limitOrder(2, Side::BUY, 100.0, 1, 2));
    assert(trades.empty());
}

void testDenseLadderTickPricesAndRange() {
    MatchingEngine engine;

    assert(engine.process(limitOrder(1, Side::SELL, 100.25, 4, 1)).empty());
    assert(engine.bestAsk());
    assert(*engine.bestAsk() == 100.25);

    const auto trades = engine.process(limitOrder(2, Side::BUY, 100.25, 4, 2));
    assert(trades.size() == 1);
    assert(trades[0].executionPrice == 100.25);

    assert(engine.process(limitOrder(3, Side::BUY, 2500.0, 1, 3)).empty());
    assert(!engine.bestBid());
}

} // namespace

int main() {
    testPartialFillsAndFifoAtSamePrice();
    testMultiLevelMatching();
    testUnmatchedLimitOrdersPersist();
    testMarketOrdersDoNotRest();
    testCancellationRemovesRestingOrder();
    testInvalidQuantityIgnored();
    testDenseLadderTickPricesAndRange();

    std::cout << "All matching tests passed.\n";
    return 0;
}
