#include "order_book.hpp"

#include <algorithm>
#include <iostream>
#include <utility>

namespace lob {

    std::vector<Trade> OrderBook::addLimitOrder(Order order) {
        std::vector<Trade> trades;

        if (order.side() == Side::Buy) {
            trades = matchBuyOrder(order);
            if (!order.isFilled()) {
                bids_[order.price()].push_back(std::move(order));
                ++order_count_;
            }
        }
        else {
            trades = matchSellOrder(order);
            if (!order.isFilled()) {
                asks_[order.price()].push_back(std::move(order));
                ++order_count_;
            }
        }

        return trades;
    }

    std::vector<Trade> OrderBook::matchBuyOrder(Order& order) {
        std::vector<Trade> trades;

        while (!order.isFilled() && !asks_.empty()) {
            auto best_ask_it = asks_.begin();
            const Price ask_price = best_ask_it->first;

            if (order.price() < ask_price) {
                break;
            }

            auto& level_orders = best_ask_it->second;
            while (!order.isFilled() && !level_orders.empty()) {
                Order& resting_ask = level_orders.front();
                const Quantity traded_qty =
                    std::min(order.remainingQuantity(), resting_ask.remainingQuantity());

                order.fill(traded_qty);
                resting_ask.fill(traded_qty);

                trades.push_back(Trade{
                    .buy_order_id = order.id(),
                    .sell_order_id = resting_ask.id(),
                    .price = ask_price,
                    .quantity = traded_qty
                    });

                if (resting_ask.isFilled()) {
                    level_orders.pop_front();
                    --order_count_;
                }
            }

            if (level_orders.empty()) {
                asks_.erase(best_ask_it);
            }
        }

        return trades;
    }

    std::vector<Trade> OrderBook::matchSellOrder(Order& order) {
        std::vector<Trade> trades;

        while (!order.isFilled() && !bids_.empty()) {
            auto best_bid_it = bids_.begin();
            const Price bid_price = best_bid_it->first;

            if (order.price() > bid_price) {
                break;
            }

            auto& level_orders = best_bid_it->second;
            while (!order.isFilled() && !level_orders.empty()) {
                Order& resting_bid = level_orders.front();
                const Quantity traded_qty =
                    std::min(order.remainingQuantity(), resting_bid.remainingQuantity());

                order.fill(traded_qty);
                resting_bid.fill(traded_qty);

                trades.push_back(Trade{
                    .buy_order_id = resting_bid.id(),
                    .sell_order_id = order.id(),
                    .price = bid_price,
                    .quantity = traded_qty
                    });

                if (resting_bid.isFilled()) {
                    level_orders.pop_front();
                    --order_count_;
                }
            }

            if (level_orders.empty()) {
                bids_.erase(best_bid_it);
            }
        }

        return trades;
    }

    std::optional<Price> OrderBook::bestBid() const noexcept {
        if (bids_.empty()) {
            return std::nullopt;
        }
        return bids_.begin()->first;
    }

    std::optional<Price> OrderBook::bestAsk() const noexcept {
        if (asks_.empty()) {
            return std::nullopt;
        }
        return asks_.begin()->first;
    }

    void OrderBook::printBook() const {
        std::cout << "=== ORDER BOOK ===\n";
        std::cout << "ASKS:\n";
        for (auto it = asks_.rbegin(); it != asks_.rend(); ++it) {
            Quantity total_qty = 0;
            for (const auto& ord : it->second) {
                total_qty += ord.remainingQuantity();
            }
            std::cout << "  Price: " << it->first << " | Qty: " << total_qty << '\n';
        }

        std::cout << "------------------\n";
        std::cout << "BIDS:\n";
        for (const auto& [price, orders] : bids_) {
            Quantity total_qty = 0;
            for (const auto& ord : orders) {
                total_qty += ord.remainingQuantity();
            }
            std::cout << "  Price: " << price << " | Qty: " << total_qty << '\n';
        }
        std::cout << "==================\n";
    }

} // namespace lob