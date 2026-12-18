#include "order_book.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

    void require(bool condition, const std::string& message) {
        if (!condition) {
            throw std::runtime_error("TEST FAILED: " + message);
        }
    }

    void testRestingOrdersNoMatch() {
        lob::OrderBook book;
        auto t1 = book.addLimitOrder({ 1, lob::Side::Buy, 10000, 10 });
        auto t2 = book.addLimitOrder({ 2, lob::Side::Sell, 10100, 15 });

        require(t1.empty() && t2.empty(), "Non-crossing orders should not trade");
        require(book.bestBid() == 10000, "Best bid should be 10000");
        require(book.bestAsk() == 10100, "Best ask should be 10100");
        require(book.orderCount() == 2, "Order count should be 2");
    }

    void testExactFullMatch() {
        lob::OrderBook book;
        book.addLimitOrder({ 1, lob::Side::Sell, 10050, 20 });
        auto trades = book.addLimitOrder({ 2, lob::Side::Buy, 10050, 20 });

        require(trades.size() == 1, "Expected 1 trade");
        require(trades[0].buy_order_id == 2 && trades[0].sell_order_id == 1, "IDs mismatch");
        require(trades[0].price == 10050 && trades[0].quantity == 20, "Price/qty mismatch");
        require(book.orderCount() == 0, "Book should be empty after exact match");
    }

    void testPriceTimePriorityAndPartialFill() {
        lob::OrderBook book;
        book.addLimitOrder({ 1, lob::Side::Sell, 10100, 10 });
        book.addLimitOrder({ 2, lob::Side::Sell, 10100, 15 });
        book.addLimitOrder({ 3, lob::Side::Sell, 10000, 10 });

        auto trades = book.addLimitOrder({ 4, lob::Side::Buy, 10150, 25 });

        require(trades.size() == 3, "Expected 3 trades");
        require(trades[0].sell_order_id == 3 && trades[0].price == 10000 && trades[0].quantity == 10,
            "Best price must match first at resting price");
        require(trades[1].sell_order_id == 1 && trades[1].price == 10100 && trades[1].quantity == 10,
            "Earlier order at same price must match first (FIFO)");
        require(trades[2].sell_order_id == 2 && trades[2].price == 10100 && trades[2].quantity == 5,
            "Remaining quantity should partially fill order #2");
        require(book.orderCount() == 1, "Only partially filled order #2 should remain");
        require(book.bestAsk() == 10100, "Best ask should still be 10100");
    }

} // namespace

int main() {
    testRestingOrdersNoMatch();
    testExactFullMatch();
    testPriceTimePriorityAndPartialFill();

    std::cout << "[PASS] All Stage 1 OrderBook tests passed.\n";
    return 0;
}