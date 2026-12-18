#pragma once

#include "types.hpp"
#include <stdexcept>

namespace lob {

    class Order {
    public:
        Order(OrderId id, Side side, Price price, Quantity quantity)
            : id_(id),
            side_(side),
            price_(price),
            initial_qty_(quantity),
            remaining_qty_(quantity) {
            if (quantity == 0) {
                throw std::invalid_argument("Order quantity must be greater than zero");
            }
        }

        OrderId id() const noexcept { return id_; }
        Side side() const noexcept { return side_; }
        Price price() const noexcept { return price_; }
        Quantity initialQuantity() const noexcept { return initial_qty_; }
        Quantity remainingQuantity() const noexcept { return remaining_qty_; }
        bool isFilled() const noexcept { return remaining_qty_ == 0; }

        void fill(Quantity qty) {
            if (qty == 0 || qty > remaining_qty_) {
                throw std::logic_error("Invalid fill quantity");
            }
            remaining_qty_ -= qty;
        }

    private:
        OrderId id_;
        Side side_;
        Price price_;
        Quantity initial_qty_;
        Quantity remaining_qty_;
    };

} // namespace lob