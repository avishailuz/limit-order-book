#pragma once

#include "order.hpp"
#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <vector>

namespace lob {

    class OrderBook {
    public:
        std::vector<Trade> addLimitOrder(Order order);

        std::optional<Price> bestBid() const noexcept;
        std::optional<Price> bestAsk() const noexcept;
        std::size_t orderCount() const noexcept { return order_count_; }

        void printBook() const;

    private:
        using OrderQueue = std::list<Order>;

        std::map<Price, OrderQueue, std::greater<Price>> bids_;
        std::map<Price, OrderQueue, std::less<Price>> asks_;
        std::size_t order_count_{ 0 };

        std::vector<Trade> matchBuyOrder(Order& order);
        std::vector<Trade> matchSellOrder(Order& order);
    };

} // namespace lob