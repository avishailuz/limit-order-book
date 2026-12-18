#include "order_book.hpp"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

namespace {

    enum class OpType {
        AddLimit,
        AddMarket,
        Cancel,
        Modify
    };

    struct WorkloadOp {
        OpType type;
        lob::OrderId id;
        lob::Side side;
        lob::Price price;
        lob::Quantity quantity;
    };

    std::vector<WorkloadOp> generateWorkload(std::size_t count) {
        std::vector<WorkloadOp> ops;
        ops.reserve(count);

        std::mt19937_64 rng(42);
        std::uniform_int_distribution<int> op_dist(0, 99);
        std::uniform_int_distribution<int> side_dist(0, 1);
        std::uniform_int_distribution<int> buy_price_dist(9950, 10010);
        std::uniform_int_distribution<int> sell_price_dist(9990, 10050);
        std::uniform_int_distribution<int> qty_dist(1, 100);
        std::uniform_int_distribution<std::uint64_t> lookback_dist(1, 250);

        lob::OrderId next_id = 1;

        for (std::size_t i = 0; i < count; ++i) {
            const int roll = op_dist(rng);
            const lob::Side side = (side_dist(rng) == 0) ? lob::Side::Buy : lob::Side::Sell;
            const auto price = static_cast<lob::Price>(
                side == lob::Side::Buy ? buy_price_dist(rng) : sell_price_dist(rng));
            const auto qty = static_cast<lob::Quantity>(qty_dist(rng));

            if (next_id <= 300 || roll < 65) {
                ops.push_back(WorkloadOp{ OpType::AddLimit, next_id++, side, price, qty });
            }
            else if (roll < 80) {
                const lob::OrderId target = next_id - lookback_dist(rng);
                ops.push_back(WorkloadOp{ OpType::Cancel, target, side, 0, 0 });
            }
            else if (roll < 92) {
                const lob::OrderId target = next_id - lookback_dist(rng);
                ops.push_back(WorkloadOp{ OpType::Modify, target, side, price, qty });
            }
            else {
                ops.push_back(WorkloadOp{ OpType::AddMarket, next_id++, side, 0, qty });
            }
        }

        return ops;
    }

} // namespace

int main() {
    constexpr std::size_t kNumOps = 200'000;
    const auto workload = generateWorkload(kNumOps);

    lob::OrderBook book;
    std::size_t total_trades = 0;
    std::size_t successful_cancels = 0;

    const auto start = std::chrono::steady_clock::now();

    for (const auto& op : workload) {
        switch (op.type) {
        case OpType::AddLimit:
            total_trades += book.addLimitOrder(
                lob::Order{ op.id, op.side, op.price, op.quantity }).size();
            break;
        case OpType::AddMarket:
            total_trades += book.addMarketOrder(op.id, op.side, op.quantity).size();
            break;
        case OpType::Cancel:
            if (book.cancelOrder(op.id)) {
                ++successful_cancels;
            }
            break;
        case OpType::Modify:
            if (auto trades = book.modifyOrder(op.id, op.price, op.quantity)) {
                total_trades += trades->size();
            }
            break;
        }
    }

    const auto end = std::chrono::steady_clock::now();
    const auto elapsed_ns =
        std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    const double elapsed_ms = static_cast<double>(elapsed_ns) / 1e6;
    const double ops_per_sec =
        static_cast<double>(kNumOps) / (static_cast<double>(elapsed_ns) / 1e9);
    const double ns_per_op = static_cast<double>(elapsed_ns) / static_cast<double>(kNumOps);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "=== Limit Order Book Benchmark ===\n";
    std::cout << "Operations:         " << kNumOps << '\n';
    std::cout << "Trades executed:    " << total_trades << '\n';
    std::cout << "Successful cancels: " << successful_cancels << '\n';
    std::cout << "Resting orders:     " << book.orderCount() << '\n';
    std::cout << "Elapsed time:       " << elapsed_ms << " ms\n";
    std::cout << "Throughput:         " << ops_per_sec << " ops/sec\n";
    std::cout << "Average latency:    " << ns_per_op << " ns/op\n";

    return 0;
}