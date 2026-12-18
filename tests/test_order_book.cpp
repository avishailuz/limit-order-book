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
        require(!book.hasOrder(1) && !book.hasOrder(2), "Filled orders must leave index");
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
        require(book.hasOrder(2) && !book.hasOrder(1) && !book.hasOrder(3), "Index mismatch");
        require(book.bestAsk() == 10100, "Best ask should still be 10100");
    }

    void testCancelOrderAndEmptyLevelCleanup() {
        lob::OrderBook book;
        book.addLimitOrder({ 1, lob::Side::Sell, 10100, 10 });
        book.addLimitOrder({ 2, lob::Side::Sell, 10200, 20 });

        require(book.cancelOrder(1), "Existing order should cancel");
        require(!book.cancelOrder(1), "Second cancel on same ID must return false");
        require(!book.hasOrder(1), "Canceled order must leave index");
        require(book.bestAsk() == 10200, "Empty best ask level must be removed");
        require(book.orderCount() == 1, "Order count should be 1");

        require(book.cancelOrder(2), "Remaining order should cancel");
        require(!book.bestAsk().has_value(), "Ask book should now be empty");
        require(book.orderCount() == 0, "Order count should be 0");
    }

    void testMarketOrderSweepsBookAndDiscardsRemainder() {
        lob::OrderBook book;
        book.addLimitOrder({ 1, lob::Side::Sell, 10100, 10 });
        book.addLimitOrder({ 2, lob::Side::Sell, 10200, 15 });

        auto trades = book.addMarketOrder(3, lob::Side::Buy, 40);

        require(trades.size() == 2, "Market order should sweep both ask levels");
        require(trades[0].sell_order_id == 1 && trades[0].price == 10100 && trades[0].quantity == 10,
            "First fill should hit 10100");
        require(trades[1].sell_order_id == 2 && trades[1].price == 10200 && trades[1].quantity == 15,
            "Second fill should hit 10200");
        require(book.orderCount() == 0, "Unfilled market remainder must not rest in book");
        require(!book.hasOrder(3), "Market order must not be indexed");
        require(!book.bestBid().has_value() && !book.bestAsk().has_value(), "Book should be empty");
    }

    void testModifyReduceQuantityKeepsPriority() {
        lob::OrderBook book;
        book.addLimitOrder({ 1, lob::Side::Buy, 10000, 20 });
        book.addLimitOrder({ 2, lob::Side::Buy, 10000, 10 });

        auto res = book.modifyOrder(1, 10000, 10);
        require(res.has_value() && res->empty(), "In-place reduction should produce no trades");

        auto trades = book.addLimitOrder({ 3, lob::Side::Sell, 10000, 10 });
        require(trades.size() == 1 && trades[0].buy_order_id == 1,
            "Reduced order #1 must keep FIFO priority ahead of #2");
        require(book.hasOrder(2) && !book.hasOrder(1), "Order #2 should still rest");
    }

    void testModifyIncreaseQuantityLosesPriority() {
        lob::OrderBook book;
        book.addLimitOrder({ 1, lob::Side::Buy, 10000, 10 });
        book.addLimitOrder({ 2, lob::Side::Buy, 10000, 10 });

        auto res = book.modifyOrder(1, 10000, 15);
        require(res.has_value() && res->empty(), "Non-crossing increase should produce no trades");

        auto trades = book.addLimitOrder({ 3, lob::Side::Sell, 10000, 10 });
        require(trades.size() == 1 && trades[0].buy_order_id == 2,
            "Order #1 lost FIFO priority, so #2 must match first");
        require(book.hasOrder(1) && !book.hasOrder(2), "Order #1 should still rest");
    }

    void testModifyPriceCanCrossAndMatch() {
        lob::OrderBook book;
        book.addLimitOrder({ 1, lob::Side::Sell, 10100, 10 });
        book.addLimitOrder({ 2, lob::Side::Buy, 10000, 10 });

        auto missing = book.modifyOrder(999, 10000, 5);
        require(!missing.has_value(), "Modifying nonexistent order must return nullopt");

        auto trades = book.modifyOrder(2, 10100, 10);
        require(trades.has_value() && trades->size() == 1, "Crossing modify should match");
        require((*trades)[0].price == 10100 && (*trades)[0].quantity == 10,
            "Trade price/qty mismatch");
        require(book.orderCount() == 0, "Book should be empty after crossing modify");
    }

} // namespace

int main() {
    testRestingOrdersNoMatch();
    testExactFullMatch();
    testPriceTimePriorityAndPartialFill();
    testCancelOrderAndEmptyLevelCleanup();
    testMarketOrderSweepsBookAndDiscardsRemainder();
    testModifyReduceQuantityKeepsPriority();
    testModifyIncreaseQuantityLosesPriority();
    testModifyPriceCanCrossAndMatch();

    std::cout << "[PASS] All 8 Stage 2 OrderBook tests passed.\n";
    return 0;
}