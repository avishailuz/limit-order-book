#include "order_book.hpp"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace lob {

    std::vector<Trade> OrderBook::addLimitOrder(Order order) {
        if (order.type() != OrderType::Limit) {
            throw std::invalid_argument("addLimitOrder requires a Limit order");
        }
        if (order_index_.contains(order.id())) {
            throw std::invalid_argument("Duplicate order ID");
        }

        std::vector<Trade> trades;

        if (order.side() == Side::Buy) {
            trades = matchBuyOrder(order);
            if (!order.isFilled()) {
                auto level_it = bids_.try_emplace(order.price()).first;
                level_it->second.push_back(std::move(order));
                auto order_it = std::prev(level_it->second.end());
                order_index_.emplace(order_it->id(), OrderLocation{
                    .side = Side::Buy,
                    .order_it = order_it,
                    .bid_level_it = level_it,
                    .ask_level_it = std::nullopt
                    });
            }
        }
        else {
            trades = matchSellOrder(order);
            if (!order.isFilled()) {
                auto level_it = asks_.try_emplace(order.price()).first;
                level_it->second.push_back(std::move(order));
                auto order_it = std::prev(level_it->second.end());
                order_index_.emplace(order_it->id(), OrderLocation{
                    .side = Side::Sell,
                    .order_it = order_it,
                    .bid_level_it = std::nullopt,
                    .ask_level_it = level_it
                    });
            }
        }

        return trades;
    }

    std::vector<Trade> OrderBook::addMarketOrder(
        OrderId id, Side side, Quantity quantity) {
        if (order_index_.contains(id)) {
            throw std::invalid_argument("Duplicate order ID");
        }

        Order order(id, side, 0, quantity, OrderType::Market);
        if (side == Side::Buy) {
            return matchBuyOrder(order);
        }
        return matchSellOrder(order);
    }

    bool OrderBook::cancelOrder(OrderId id) {
        auto index_it = order_index_.find(id);
        if (index_it == order_index_.end()) {
            return false;
        }

        const OrderLocation loc = index_it->second;
        order_index_.erase(index_it);

        if (loc.side == Side::Buy) {
            auto level_it = *loc.bid_level_it;
            level_it->second.erase(loc.order_it);
            if (level_it->second.empty()) {
                bids_.erase(level_it);
            }
        }
        else {
            auto level_it = *loc.ask_level_it;
            level_it->second.erase(loc.order_it);
            if (level_it->second.empty()) {
                asks_.erase(level_it);
            }
        }

        return true;
    }

    std::optional<std::vector<Trade>> OrderBook::modifyOrder(
        OrderId id, Price new_price, Quantity new_quantity) {
        if (new_quantity == 0) {
            throw std::invalid_argument("Modified quantity must be greater than zero");
        }

        auto index_it = order_index_.find(id);
        if (index_it == order_index_.end()) {
            return std::nullopt;
        }

        Order& existing = *(index_it->second.order_it);
        if (new_price == existing.price() &&
            new_quantity <= existing.remainingQuantity()) {
            if (new_quantity < existing.remainingQuantity()) {
                existing.reduceQuantity(new_quantity);
            }
            return std::vector<Trade>{};
        }

        const Side side = existing.side();
        cancelOrder(id);
        return addLimitOrder(Order{ id, side, new_price, new_quantity });
    }

    std::vector<Trade> OrderBook::matchBuyOrder(Order& order) {
        std::vector<Trade> trades;

        while (!order.isFilled() && !asks_.empty()) {
            auto best_ask_it = asks_.begin();
            const Price ask_price = best_ask_it->first;

            if (order.type() == OrderType::Limit && order.price() < ask_price) {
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
                    order_index_.erase(resting_ask.id());
                    level_orders.pop_front();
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

            if (order.type() == OrderType::Limit && order.price() > bid_price) {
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
                    order_index_.erase(resting_bid.id());
                    level_orders.pop_front();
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