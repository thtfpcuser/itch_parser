#pragma once

#include "messages.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

namespace itch {
namespace detail {

// Optional handler hooks: compile only if Handler defines the matching on_*.
template <typename H>
auto invoke(H& h, const SystemEvent& m, int) -> decltype(h.on_system_event(m), void()) {
    h.on_system_event(m);
}
template <typename H>
void invoke(H&, const SystemEvent&, long) {}

template <typename H>
auto invoke(H& h, const StockDirectory& m, int) -> decltype(h.on_stock_directory(m), void()) {
    h.on_stock_directory(m);
}
template <typename H>
void invoke(H&, const StockDirectory&, long) {}

template <typename H>
auto invoke(H& h, const StockTradingAction& m, int)
    -> decltype(h.on_stock_trading_action(m), void()) {
    h.on_stock_trading_action(m);
}
template <typename H>
void invoke(H&, const StockTradingAction&, long) {}

template <typename H>
auto invoke(H& h, const RegSho& m, int) -> decltype(h.on_reg_sho(m), void()) {
    h.on_reg_sho(m);
}
template <typename H>
void invoke(H&, const RegSho&, long) {}

template <typename H>
auto invoke(H& h, const MarketParticipantPosition& m, int)
    -> decltype(h.on_market_participant_position(m), void()) {
    h.on_market_participant_position(m);
}
template <typename H>
void invoke(H&, const MarketParticipantPosition&, long) {}

template <typename H>
auto invoke(H& h, const MwcbDecline& m, int) -> decltype(h.on_mwcb_decline(m), void()) {
    h.on_mwcb_decline(m);
}
template <typename H>
void invoke(H&, const MwcbDecline&, long) {}

template <typename H>
auto invoke(H& h, const MwcbStatus& m, int) -> decltype(h.on_mwcb_status(m), void()) {
    h.on_mwcb_status(m);
}
template <typename H>
void invoke(H&, const MwcbStatus&, long) {}

template <typename H>
auto invoke(H& h, const IpoQuotingPeriod& m, int) -> decltype(h.on_ipo_quoting(m), void()) {
    h.on_ipo_quoting(m);
}
template <typename H>
void invoke(H&, const IpoQuotingPeriod&, long) {}

template <typename H>
auto invoke(H& h, const AddOrder& m, int) -> decltype(h.on_add_order(m), void()) {
    h.on_add_order(m);
}
template <typename H>
void invoke(H&, const AddOrder&, long) {}

template <typename H>
auto invoke(H& h, const AddOrderMpid& m, int) -> decltype(h.on_add_order_mpid(m), void()) {
    h.on_add_order_mpid(m);
}
template <typename H>
void invoke(H&, const AddOrderMpid&, long) {}

template <typename H>
auto invoke(H& h, const OrderExecuted& m, int) -> decltype(h.on_order_executed(m), void()) {
    h.on_order_executed(m);
}
template <typename H>
void invoke(H&, const OrderExecuted&, long) {}

template <typename H>
auto invoke(H& h, const OrderExecutedWithPrice& m, int)
    -> decltype(h.on_order_executed_with_price(m), void()) {
    h.on_order_executed_with_price(m);
}
template <typename H>
void invoke(H&, const OrderExecutedWithPrice&, long) {}

template <typename H>
auto invoke(H& h, const OrderCancel& m, int) -> decltype(h.on_order_cancel(m), void()) {
    h.on_order_cancel(m);
}
template <typename H>
void invoke(H&, const OrderCancel&, long) {}

template <typename H>
auto invoke(H& h, const OrderDelete& m, int) -> decltype(h.on_order_delete(m), void()) {
    h.on_order_delete(m);
}
template <typename H>
void invoke(H&, const OrderDelete&, long) {}

template <typename H>
auto invoke(H& h, const OrderReplace& m, int) -> decltype(h.on_order_replace(m), void()) {
    h.on_order_replace(m);
}
template <typename H>
void invoke(H&, const OrderReplace&, long) {}

template <typename H>
auto invoke(H& h, const Trade& m, int) -> decltype(h.on_trade(m), void()) {
    h.on_trade(m);
}
template <typename H>
void invoke(H&, const Trade&, long) {}

template <typename H>
auto invoke(H& h, const CrossTrade& m, int) -> decltype(h.on_cross_trade(m), void()) {
    h.on_cross_trade(m);
}
template <typename H>
void invoke(H&, const CrossTrade&, long) {}

template <typename H>
auto invoke(H& h, const BrokenTrade& m, int) -> decltype(h.on_broken_trade(m), void()) {
    h.on_broken_trade(m);
}
template <typename H>
void invoke(H&, const BrokenTrade&, long) {}

template <typename H>
auto invoke(H& h, const Noii& m, int) -> decltype(h.on_noii(m), void()) {
    h.on_noii(m);
}
template <typename H>
void invoke(H&, const Noii&, long) {}

template <typename H>
auto invoke(H& h, const Rpii& m, int) -> decltype(h.on_rpii(m), void()) {
    h.on_rpii(m);
}
template <typename H>
void invoke(H&, const Rpii&, long) {}

}  // namespace detail

// Result of scanning a length-prefixed ITCH daily file.
struct ParseFileResult {
    std::uint64_t messages = 0;
    bool truncated_eof = false;   // incomplete final frame at end of buffer
    std::size_t truncate_offset = 0;
    std::size_t truncate_need = 0;
    std::size_t truncate_have = 0;
};

// Handler with optional on_* methods. Unknown / short messages call on_unknown / on_error.
// End-of-file truncation calls on_truncated (soft) instead of on_error.
template <typename Handler>
class Parser {
public:
    explicit Parser(Handler& handler) : handler_(handler) {}

private:
    Handler& handler_;

    void call_unknown(char type, const std::uint8_t* data, std::size_t len) {
        call_unknown_impl(type, data, len, 0);
    }

    template <typename H = Handler>
    auto call_unknown_impl(char type, const std::uint8_t* data, std::size_t len, int)
        -> decltype(std::declval<H&>().on_unknown(type, data, len), void()) {
        handler_.on_unknown(type, data, len);
    }

    void call_unknown_impl(char, const std::uint8_t*, std::size_t, long) {}

    void call_error(const std::string& what) { call_error_impl(what, 0); }

    template <typename H = Handler>
    auto call_error_impl(const std::string& what, int)
        -> decltype(std::declval<H&>().on_error(what), void()) {
        handler_.on_error(what);
    }

    void call_error_impl(const std::string&, long) {}

    void report_eof_truncation(const ParseFileResult& result) {
        report_eof_truncation_impl(result, 0);
    }

    template <typename H = Handler>
    auto report_eof_truncation_impl(const ParseFileResult& result, int)
        -> decltype(std::declval<H&>().on_truncated(result), void()) {
        handler_.on_truncated(result);
    }

    void report_eof_truncation_impl(const ParseFileResult&, long) {}

    template <typename Msg, std::size_t Expected, typename DecodeFn>
    void dispatch(const std::uint8_t* data, std::size_t len, DecodeFn decode) {
        if (len < Expected) {
            call_error(std::string("message '") + static_cast<char>(data[0]) +
                       "' too short: " + std::to_string(len) + " < " +
                       std::to_string(Expected));
            return;
        }
        const Msg msg = decode(data);
        detail::invoke(handler_, msg, 0);
    }

public:
    // Decode one ITCH payload (no 2-byte length prefix).
    void parse_message(const std::uint8_t* data, std::size_t len) {
        if (len == 0) {
            call_error("empty message");
            return;
        }
        const char type = static_cast<char>(data[0]);
        switch (type) {
            case 'S':
                return dispatch<SystemEvent, size::SystemEvent>(data, len, &decode_system_event);
            case 'R':
                return dispatch<StockDirectory, size::StockDirectory>(
                    data, len, &decode_stock_directory);
            case 'H':
                return dispatch<StockTradingAction, size::StockTradingAction>(
                    data, len, &decode_stock_trading_action);
            case 'Y':
                return dispatch<RegSho, size::RegSho>(data, len, &decode_reg_sho);
            case 'L':
                return dispatch<MarketParticipantPosition, size::MarketParticipantPosition>(
                    data, len, &decode_market_participant_position);
            case 'V':
                return dispatch<MwcbDecline, size::MwcbDecline>(data, len, &decode_mwcb_decline);
            case 'W':
                return dispatch<MwcbStatus, size::MwcbStatus>(data, len, &decode_mwcb_status);
            case 'K':
                return dispatch<IpoQuotingPeriod, size::IpoQuoting>(data, len, &decode_ipo_quoting);
            case 'A':
                return dispatch<AddOrder, size::AddOrder>(data, len, &decode_add_order);
            case 'F':
                return dispatch<AddOrderMpid, size::AddOrderMpid>(data, len, &decode_add_order_mpid);
            case 'E':
                return dispatch<OrderExecuted, size::OrderExecuted>(
                    data, len, &decode_order_executed);
            case 'C':
                return dispatch<OrderExecutedWithPrice, size::OrderExecutedWithPrice>(
                    data, len, &decode_order_executed_with_price);
            case 'X':
                return dispatch<OrderCancel, size::OrderCancel>(data, len, &decode_order_cancel);
            case 'D':
                return dispatch<OrderDelete, size::OrderDelete>(data, len, &decode_order_delete);
            case 'U':
                return dispatch<OrderReplace, size::OrderReplace>(data, len, &decode_order_replace);
            case 'P':
                return dispatch<Trade, size::Trade>(data, len, &decode_trade);
            case 'Q':
                return dispatch<CrossTrade, size::CrossTrade>(data, len, &decode_cross_trade);
            case 'B':
                return dispatch<BrokenTrade, size::BrokenTrade>(data, len, &decode_broken_trade);
            case 'I':
                return dispatch<Noii, size::Noii>(data, len, &decode_noii);
            case 'N':
                return dispatch<Rpii, size::Rpii>(data, len, &decode_rpii);
            default:
                call_unknown(type, data, len);
                return;
        }
    }

    // Nasdaq daily binary file: [uint16 BE length][payload]...
    // Complete messages are parsed; a cut-off final frame is reported as truncated_eof
    // (e.g. a partial sample cut mid-frame) and does not invoke on_error.
    ParseFileResult parse_file_buffer(const std::uint8_t* data, std::size_t size) {
        ParseFileResult result;
        std::size_t off = 0;
        while (off + 2 <= size) {
            const std::uint16_t msg_len = be16(data + off);
            const std::size_t frame_off = off;
            off += 2;
            if (off + msg_len > size) {
                result.truncated_eof = true;
                result.truncate_offset = frame_off;
                result.truncate_need = msg_len;
                result.truncate_have = size - off;
                report_eof_truncation(result);
                break;
            }
            parse_message(data + off, msg_len);
            off += msg_len;
            ++result.messages;
        }
        // Fewer than 2 bytes left: incomplete length prefix at EOF.
        if (off < size && off + 2 > size) {
            result.truncated_eof = true;
            result.truncate_offset = off;
            result.truncate_need = 2;
            result.truncate_have = size - off;
            report_eof_truncation(result);
        }
        return result;
    }
};

}  // namespace itch
