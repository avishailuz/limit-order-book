#pragma once

#include "order.hpp"
#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

namespace lob {

    class OrderBook {
    public:
        std::vector<Trade> addLimitOrder(Order order);
        std::vector<Trade> addMarketOrder(OrderId id, Side side, Quantity quantity);
        bool cancelOrder(OrderId id);
        std::optional<std::vector<Trade>> modifyOrder(
            OrderId id, Price new_price, Quantity new_quantity);

        bool hasOrder(OrderId id) const noexcept { return order_index_.contains(id); }
        std::optional<Price> bestBid() const noexcept;
        std::optional<Price> bestAsk() const noexcept;
        std::size_t orderCount() const noexcept { return order_index_.size(); }

        void printBook() const;

    private:
        using OrderQueue = std::list<Order>;
        using BidMap = std::map<Price, OrderQueue, std::greater<Price>>;
        using AskMap = std::map<Price, OrderQueue, std::less<Price>>;

        struct OrderLocation {
            Side side;
            OrderQueue::iterator order_it;
            std::optional<BidMap::iterator> bid_level_it;
            std::optional<AskMap::iterator> ask_level_it;
        };

        BidMap bids_;
        AskMap asks_;
        std::unordered_map<OrderId, OrderLocation> order_index_;

        std::vector<Trade> matchBuyOrder(Order& order);
        std::vector<Trade> matchSellOrder(Order& order);
    };

} // namespace lob