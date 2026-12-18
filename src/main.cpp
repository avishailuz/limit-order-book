#include "order_book.hpp"
#include <iostream>

int main() {
    lob::OrderBook book;

    book.addLimitOrder({ 1, lob::Side::Sell, 10200, 50 });
    book.addLimitOrder({ 2, lob::Side::Sell, 10100, 30 });
    book.addLimitOrder({ 3, lob::Side::Buy,  10000, 40 });
    book.addLimitOrder({ 4, lob::Side::Buy,   9900, 25 });

    std::cout << "Initial book:\n";
    book.printBook();

    // O(1) cancel
    std::cout << "\nCancel order #4: "
        << (book.cancelOrder(4) ? "Success" : "Not found") << '\n';

    // Modify buy #3 (reduce quantity keeps priority)
    book.modifyOrder(3, 10000, 20);
    std::cout << "Modified order #3 to qty 20 at 10000.\n";

    // Market buy sweeps asks
    auto trades = book.addMarketOrder(5, lob::Side::Buy, 45);
    std::cout << "\nMarket buy trades:\n";
    for (const auto& t : trades) {
        std::cout << "  Buy #" << t.buy_order_id
            << " matched Sell #" << t.sell_order_id
            << " | Price: " << t.price
            << " | Qty: " << t.quantity << '\n';
    }

    std::cout << "\nFinal book:\n";
    book.printBook();
    return 0;
}