#pragma once

#include "messages.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace itch {

// Handler with optional on_* methods. Unknown / short messages call on_unknown / on_error.
template <typename Handler>
class Parser {
public:
    explicit Parser(Handler& handler) : handler_(handler) {}

    // Decode one ITCH payload (no 2-byte length prefix).
    void parse_message(const std::uint8_t* data, std::size_t len) {
        if (len == 0) {
            call_error("empty message");
            return;
        }
        const char type = static_cast<char>(data[0]);
        switch (type) {
            case 'S':
                return dispatch<SystemEvent, size::SystemEvent>(
                    data, len, &Handler::on_system_event, &decode_system_event);
            case 'R':
                return dispatch<StockDirectory, size::StockDirectory>(
                    data, len, &Handler::on_stock_directory, &decode_stock_directory);
            case 'H':
                return dispatch<StockTradingAction, size::StockTradingAction>(
                    data, len, &Handler::on_stock_trading_action, &decode_stock_trading_action);
            case 'Y':
                return dispatch<RegSho, size::RegSho>(
                    data, len, &Handler::on_reg_sho, &decode_reg_sho);
            case 'L':
                return dispatch<MarketParticipantPosition, size::MarketParticipantPosition>(
                    data, len, &Handler::on_market_participant_position,
                    &decode_market_participant_position);
            case 'V':
                return dispatch<MwcbDecline, size::MwcbDecline>(
                    data, len, &Handler::on_mwcb_decline, &decode_mwcb_decline);
            case 'W':
                return dispatch<MwcbStatus, size::MwcbStatus>(
                    data, len, &Handler::on_mwcb_status, &decode_mwcb_status);
            case 'K':
                return dispatch<IpoQuotingPeriod, size::IpoQuoting>(
                    data, len, &Handler::on_ipo_quoting, &decode_ipo_quoting);
            case 'A':
                return dispatch<AddOrder, size::AddOrder>(
                    data, len, &Handler::on_add_order, &decode_add_order);
            case 'F':
                return dispatch<AddOrderMpid, size::AddOrderMpid>(
                    data, len, &Handler::on_add_order_mpid, &decode_add_order_mpid);
            case 'E':
                return dispatch<OrderExecuted, size::OrderExecuted>(
                    data, len, &Handler::on_order_executed, &decode_order_executed);
            case 'C':
                return dispatch<OrderExecutedWithPrice, size::OrderExecutedWithPrice>(
                    data, len, &Handler::on_order_executed_with_price,
                    &decode_order_executed_with_price);
            case 'X':
                return dispatch<OrderCancel, size::OrderCancel>(
                    data, len, &Handler::on_order_cancel, &decode_order_cancel);
            case 'D':
                return dispatch<OrderDelete, size::OrderDelete>(
                    data, len, &Handler::on_order_delete, &decode_order_delete);
            case 'U':
                return dispatch<OrderReplace, size::OrderReplace>(
                    data, len, &Handler::on_order_replace, &decode_order_replace);
            case 'P':
                return dispatch<Trade, size::Trade>(
                    data, len, &Handler::on_trade, &decode_trade);
            case 'Q':
                return dispatch<CrossTrade, size::CrossTrade>(
                    data, len, &Handler::on_cross_trade, &decode_cross_trade);
            case 'B':
                return dispatch<BrokenTrade, size::BrokenTrade>(
                    data, len, &Handler::on_broken_trade, &decode_broken_trade);
            case 'I':
                return dispatch<Noii, size::Noii>(
                    data, len, &Handler::on_noii, &decode_noii);
            case 'N':
                return dispatch<Rpii, size::Rpii>(
                    data, len, &Handler::on_rpii, &decode_rpii);
            default:
                call_unknown(type, data, len);
                return;
        }
    }

    // Nasdaq daily binary file: [uint16 BE length][payload]...
    // Returns number of complete messages parsed. Truncated trailing bytes are reported via on_error.
    std::uint64_t parse_file_buffer(const std::uint8_t* data, std::size_t size) {
        std::size_t off = 0;
        std::uint64_t count = 0;
        while (off + 2 <= size) {
            const std::uint16_t msg_len = be16(data + off);
            off += 2;
            if (off + msg_len > size) {
                call_error("truncated message at offset " + std::to_string(off - 2) +
                           " (need " + std::to_string(msg_len) + " bytes, have " +
                           std::to_string(size - off) + ")");
                break;
            }
            parse_message(data + off, msg_len);
            off += msg_len;
            ++count;
        }
        if (off < size && off + 2 > size) {
            call_error("trailing " + std::to_string(size - off) + " byte(s) after last message");
        }
        return count;
    }

private:
    Handler& handler_;

    template <typename Msg, std::size_t Expected, typename MemFn, typename DecodeFn>
    void dispatch(const std::uint8_t* data, std::size_t len, MemFn memfn, DecodeFn decode) {
        if (len < Expected) {
            call_error(std::string("message '") + static_cast<char>(data[0]) +
                       "' too short: " + std::to_string(len) + " < " +
                       std::to_string(Expected));
            return;
        }
        const Msg msg = decode(data);
        call(memfn, msg);
    }

    template <typename MemFn, typename Msg>
    void call(MemFn memfn, const Msg& msg) {
        call_impl(memfn, msg, 0);
    }

    template <typename MemFn, typename Msg>
    auto call_impl(MemFn memfn, const Msg& msg, int)
        -> decltype((handler_.*memfn)(msg), void()) {
        (handler_.*memfn)(msg);
    }

    template <typename MemFn, typename Msg>
    void call_impl(MemFn, const Msg&, long) {
        // Handler has no matching on_* - ignore.
    }

    void call_unknown(char type, const std::uint8_t* data, std::size_t len) {
        call_unknown_impl(type, data, len, 0);
    }

    template <typename H = Handler>
    auto call_unknown_impl(char type, const std::uint8_t* data, std::size_t len, int)
        -> decltype(std::declval<H&>().on_unknown(type, data, len), void()) {
        handler_.on_unknown(type, data, len);
    }

    void call_unknown_impl(char, const std::uint8_t*, std::size_t, long) {}

    void call_error(const std::string& what) {
        call_error_impl(what, 0);
    }

    template <typename H = Handler>
    auto call_error_impl(const std::string& what, int)
        -> decltype(std::declval<H&>().on_error(what), void()) {
        handler_.on_error(what);
    }

    void call_error_impl(const std::string&, long) {}
};

}  // namespace itch
