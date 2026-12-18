#pragma once

#include "messages.hpp"
#include "types.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>

namespace itch {

// Running per-stock VWAP from ITCH 5.0 trade-related messages.
//
// Counted toward VWAP (Nasdaq time-and-sales / volume practice):
//   P  Trade (non-cross)
//   Q  Cross Trade
//   E  Order Executed          (price from resting order)
//   C  Order Executed w/ Price when printable == 'Y'
// Non-printable C is skipped to avoid double-counting with cross bulk prints.
//
// A/F/X/D/U maintain a day order map so E/C can resolve symbol + price.
struct VwapEngine {
    struct Order {
        std::string stock;
        std::uint32_t price = 0;   // Price (4) raw
        std::uint32_t shares = 0;  // remaining displayed size
    };

    struct Stats {
        // Sum of (price_raw * shares); VWAP dollars = notional / (volume * 10000)
        std::uint64_t notional_raw = 0;
        std::uint64_t volume = 0;

        double vwap() const {
            if (volume == 0) {
                return 0.0;
            }
            return static_cast<double>(notional_raw) /
                   (static_cast<double>(volume) * 10000.0);
        }
    };

    std::unordered_map<std::uint64_t, Order> orders;
    std::unordered_map<std::string, Stats> by_stock;

    std::uint64_t trade_count = 0;
    std::uint64_t skipped_nonprintable = 0;
    std::uint64_t missing_orders = 0;

    void on_add_order(const AddOrder& m) {
        orders[m.order_ref] = Order{m.stock.str(), m.price, m.shares};
    }

    void on_add_order_mpid(const AddOrderMpid& m) { on_add_order(m.base); }

    void on_order_cancel(const OrderCancel& m) {
        auto it = orders.find(m.order_ref);
        if (it == orders.end()) {
            return;
        }
        if (m.canceled_shares >= it->second.shares) {
            orders.erase(it);
        } else {
            it->second.shares -= m.canceled_shares;
        }
    }

    void on_order_delete(const OrderDelete& m) { orders.erase(m.order_ref); }

    void on_order_replace(const OrderReplace& m) {
        auto it = orders.find(m.original_order_ref);
        if (it == orders.end()) {
            return;
        }
        Order kept = it->second;
        orders.erase(it);
        kept.price = m.price;
        kept.shares = m.shares;
        orders[m.new_order_ref] = std::move(kept);
    }

    // Returns true if a VWAP trade was applied; stock/stats filled when true.
    bool on_order_executed(const OrderExecuted& m, std::string& stock_out, Stats& stats_out) {
        auto it = orders.find(m.order_ref);
        if (it == orders.end()) {
            ++missing_orders;
            return false;
        }
        const std::uint32_t px = it->second.price;
        const std::string stock = it->second.stock;
        if (m.executed_shares >= it->second.shares) {
            orders.erase(it);
        } else {
            it->second.shares -= m.executed_shares;
        }
        return apply_trade(stock, px, m.executed_shares, stock_out, stats_out);
    }

    bool on_order_executed_with_price(const OrderExecutedWithPrice& m,
                                      std::string& stock_out,
                                      Stats& stats_out) {
        auto it = orders.find(m.base.order_ref);
        if (it == orders.end()) {
            ++missing_orders;
            return false;
        }
        const std::string stock = it->second.stock;
        if (m.base.executed_shares >= it->second.shares) {
            orders.erase(it);
        } else {
            it->second.shares -= m.base.executed_shares;
        }
        if (m.printable != 'Y') {
            ++skipped_nonprintable;
            return false;
        }
        return apply_trade(stock, m.execution_price, m.base.executed_shares, stock_out, stats_out);
    }

    bool on_trade(const Trade& m, std::string& stock_out, Stats& stats_out) {
        return apply_trade(m.stock.str(), m.price, m.shares, stock_out, stats_out);
    }

    bool on_cross_trade(const CrossTrade& m, std::string& stock_out, Stats& stats_out) {
        if (m.shares == 0) {
            return false;
        }
        // Cross shares is uint64; clamp to what we track if enormous (still fine for VWAP).
        const std::uint32_t qty =
            m.shares > 0xFFFFFFFFull ? 0xFFFFFFFFu : static_cast<std::uint32_t>(m.shares);
        return apply_trade(m.stock.str(), m.cross_price, qty, stock_out, stats_out);
    }

private:
    bool apply_trade(const std::string& stock,
                     std::uint32_t price_raw,
                     std::uint32_t shares,
                     std::string& stock_out,
                     Stats& stats_out) {
        if (shares == 0 || stock.empty()) {
            return false;
        }
        Stats& s = by_stock[stock];
        s.notional_raw += static_cast<std::uint64_t>(price_raw) * shares;
        s.volume += shares;
        ++trade_count;
        stock_out = stock;
        stats_out = s;
        return true;
    }
};

}  // namespace itch
