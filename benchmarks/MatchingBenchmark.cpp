#include "engine/matchingengine.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>

namespace {

Order randomOrder(int id, std::mt19937& rng) {
    std::uniform_int_distribution<int> sideDistribution(0, 1);
    std::uniform_int_distribution<int> typeDistribution(1, 100);
    std::uniform_int_distribution<int> priceDistribution(95, 105);
    std::uniform_int_distribution<int> quantityDistribution(1, 100);

    const Side side = sideDistribution(rng) == 0 ? Side::BUY : Side::SELL;
    const OrderType type =
        typeDistribution(rng) <= 5 ? OrderType::MARKET : OrderType::LIMIT;
    const double price = static_cast<double>(priceDistribution(rng));
    const int quantity = quantityDistribution(rng);

    return Order(id, "AAPL", side, type, price, quantity, id);
}

void countTrade(const Trade&, void* context) {
    auto* tradeCount = static_cast<std::size_t*>(context);
    ++(*tradeCount);
}

} // namespace

int main() {
    constexpr int orderCount = 100000;

    MatchingEngine engine;
    std::mt19937 rng(42);
    std::vector<Order> orders;
    orders.reserve(orderCount);

    for (int id = 1; id <= orderCount; ++id) {
        orders.push_back(randomOrder(id, rng));
    }

    std::vector<long long> latenciesNs;
    latenciesNs.reserve(orderCount);

    std::size_t tradeCount = 0;
    const auto benchmarkStart = std::chrono::high_resolution_clock::now();

    for (const auto& order : orders) {
        const auto orderStart = std::chrono::high_resolution_clock::now();
        engine.process(order, countTrade, &tradeCount);
        const auto orderEnd = std::chrono::high_resolution_clock::now();

        latenciesNs.push_back(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                orderEnd - orderStart)
                .count());
    }

    const auto benchmarkEnd = std::chrono::high_resolution_clock::now();
    const auto totalNs =
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            benchmarkEnd - benchmarkStart)
            .count();

    std::sort(latenciesNs.begin(), latenciesNs.end());

    const double seconds = static_cast<double>(totalNs) / 1'000'000'000.0;
    const double ordersPerSecond = static_cast<double>(orderCount) / seconds;
    const auto p50Ns = latenciesNs[latenciesNs.size() / 2];
    const auto p99Ns = latenciesNs[latenciesNs.size() * 99 / 100];

    std::cout << "Orders processed: " << orderCount << '\n';
    std::cout << "Trades generated: " << tradeCount << '\n';
    std::cout << "Throughput: " << ordersPerSecond << " orders/sec\n";
    std::cout << "p50 latency: " << p50Ns / 1000.0 << " us\n";
    std::cout << "p99 latency: " << p99Ns / 1000.0 << " us\n";

    return 0;
}
