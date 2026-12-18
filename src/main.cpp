#include "order_book.hpp"
#include <iostream>

int main() {
    lob::OrderBook book;

    // Resting sell orders
    book.addLimitOrder({ 1, lob::Side::Sell, 10200, 50 });
    book.addLimitOrder({ 2, lob::Side::Sell, 10100, 30 });
    book.addLimitOrder({ 3, lob::Side::Buy,  10000, 40 });

    std::cout << "Initial book:\n";
    book.printBook();

    // Aggressive buy order that sweeps 10100 and partially fills 10200
    auto trades = book.addLimitOrder({ 4, lob::Side::Buy, 10200, 45 });

    std::cout << "\nExecuted trades:\n";
    for (const auto& t : trades) {
        std::cout << "  Buy #" << t.buy_order_id
            << " matched Sell #" << t.sell_order_id
            << " | Price: " << t.price
            << " | Qty: " << t.quantity << '\n';
    }

    std::cout << "\nBook after matching:\n";
    book.printBook();
    return 0;
}