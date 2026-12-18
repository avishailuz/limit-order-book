#pragma once

#include <cstdint>

namespace lob {

    using OrderId = std::uint64_t;
    using Price = std::uint64_t;     // Fixed-point ticks (e.g., 10050 = $100.50)
    using Quantity = std::uint32_t;

    enum class Side {
        Buy,
        Sell
    };

    enum class OrderType {
        Limit,
        Market
    };

    struct Trade {
        OrderId buy_order_id;
        OrderId sell_order_id;
        Price price;
        Quantity quantity;
    };

} // namespace lob