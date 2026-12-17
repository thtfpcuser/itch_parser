#pragma once

#include "endian.hpp"
#include "types.hpp"

#include <cstddef>
#include <cstdint>

namespace itch {

// Expected payload sizes from NQTV ITCH 5.0 (message body only, no length prefix).
namespace size {
constexpr std::size_t SystemEvent = 12;
constexpr std::size_t StockDirectory = 39;
constexpr std::size_t StockTradingAction = 25;
constexpr std::size_t RegSho = 20;
constexpr std::size_t MarketParticipantPosition = 26;
constexpr std::size_t MwcbDecline = 35;
constexpr std::size_t MwcbStatus = 12;
constexpr std::size_t IpoQuoting = 28;
constexpr std::size_t AddOrder = 36;
constexpr std::size_t AddOrderMpid = 40;
constexpr std::size_t OrderExecuted = 31;
constexpr std::size_t OrderExecutedWithPrice = 36;
constexpr std::size_t OrderCancel = 23;
constexpr std::size_t OrderDelete = 19;
constexpr std::size_t OrderReplace = 35;
constexpr std::size_t Trade = 44;
constexpr std::size_t CrossTrade = 40;
constexpr std::size_t BrokenTrade = 19;
constexpr std::size_t Noii = 50;
constexpr std::size_t Rpii = 20;
}  // namespace size

struct CommonHeader {
    char message_type = 0;
    std::uint16_t stock_locate = 0;
    std::uint16_t tracking_number = 0;
    std::uint64_t timestamp_ns = 0;  // nanoseconds since midnight
};

inline CommonHeader read_common(const std::uint8_t* p) {
    CommonHeader h;
    h.message_type = static_cast<char>(p[0]);
    h.stock_locate = be16(p + 1);
    h.tracking_number = be16(p + 3);
    h.timestamp_ns = be48(p + 5);
    return h;
}

struct SystemEvent {
    CommonHeader hdr;
    char event_code = 0;
};

inline SystemEvent decode_system_event(const std::uint8_t* p) {
    SystemEvent m;
    m.hdr = read_common(p);
    m.event_code = static_cast<char>(p[11]);
    return m;
}

struct StockDirectory {
    CommonHeader hdr;
    Stock8 stock;
    char market_category = 0;
    char financial_status = 0;
    std::uint32_t round_lot_size = 0;
    char round_lots_only = 0;
    char issue_classification = 0;
    IssueSubType2 issue_subtype;
    char authenticity = 0;
    char short_sale_threshold = 0;
    char ipo_flag = 0;
    char luld_ref_price_tier = 0;
    char etp_flag = 0;
    std::uint32_t etp_leverage_factor = 0;
    char inverse_indicator = 0;
};

inline StockDirectory decode_stock_directory(const std::uint8_t* p) {
    StockDirectory m;
    m.hdr = read_common(p);
    m.stock.assign(p + 11);
    m.market_category = static_cast<char>(p[19]);
    m.financial_status = static_cast<char>(p[20]);
    m.round_lot_size = be32(p + 21);
    m.round_lots_only = static_cast<char>(p[25]);
    m.issue_classification = static_cast<char>(p[26]);
    m.issue_subtype.assign(p + 27);
    m.authenticity = static_cast<char>(p[29]);
    m.short_sale_threshold = static_cast<char>(p[30]);
    m.ipo_flag = static_cast<char>(p[31]);
    m.luld_ref_price_tier = static_cast<char>(p[32]);
    m.etp_flag = static_cast<char>(p[33]);
    m.etp_leverage_factor = be32(p + 34);
    m.inverse_indicator = static_cast<char>(p[38]);
    return m;
}

struct StockTradingAction {
    CommonHeader hdr;
    Stock8 stock;
    char trading_state = 0;
    char reserved = 0;
    Reason4 reason;
};

inline StockTradingAction decode_stock_trading_action(const std::uint8_t* p) {
    StockTradingAction m;
    m.hdr = read_common(p);
    m.stock.assign(p + 11);
    m.trading_state = static_cast<char>(p[19]);
    m.reserved = static_cast<char>(p[20]);
    m.reason.assign(p + 21);
    return m;
}

struct RegSho {
    CommonHeader hdr;
    Stock8 stock;
    char reg_sho_action = 0;
};

inline RegSho decode_reg_sho(const std::uint8_t* p) {
    RegSho m;
    m.hdr = read_common(p);
    m.stock.assign(p + 11);
    m.reg_sho_action = static_cast<char>(p[19]);
    return m;
}

struct MarketParticipantPosition {
    CommonHeader hdr;
    Mpid4 mpid;
    Stock8 stock;
    char primary_market_maker = 0;
    char market_maker_mode = 0;
    char market_participant_state = 0;
};

inline MarketParticipantPosition decode_market_participant_position(const std::uint8_t* p) {
    MarketParticipantPosition m;
    m.hdr = read_common(p);
    m.mpid.assign(p + 11);
    m.stock.assign(p + 15);
    m.primary_market_maker = static_cast<char>(p[23]);
    m.market_maker_mode = static_cast<char>(p[24]);
    m.market_participant_state = static_cast<char>(p[25]);
    return m;
}

struct MwcbDecline {
    CommonHeader hdr;
    std::uint64_t level1 = 0;  // Price (8)
    std::uint64_t level2 = 0;
    std::uint64_t level3 = 0;
};

inline MwcbDecline decode_mwcb_decline(const std::uint8_t* p) {
    MwcbDecline m;
    m.hdr = read_common(p);
    m.level1 = be64(p + 11);
    m.level2 = be64(p + 19);
    m.level3 = be64(p + 27);
    return m;
}

struct MwcbStatus {
    CommonHeader hdr;
    char breached_level = 0;
};

inline MwcbStatus decode_mwcb_status(const std::uint8_t* p) {
    MwcbStatus m;
    m.hdr = read_common(p);
    m.breached_level = static_cast<char>(p[11]);
    return m;
}

struct IpoQuotingPeriod {
    CommonHeader hdr;
    Stock8 stock;
    std::uint32_t ipo_quotation_release_time = 0;  // seconds since midnight
    char ipo_quotation_release_qualifier = 0;
    std::uint32_t ipo_price = 0;  // Price (4)
};

inline IpoQuotingPeriod decode_ipo_quoting(const std::uint8_t* p) {
    IpoQuotingPeriod m;
    m.hdr = read_common(p);
    m.stock.assign(p + 11);
    m.ipo_quotation_release_time = be32(p + 19);
    m.ipo_quotation_release_qualifier = static_cast<char>(p[23]);
    m.ipo_price = be32(p + 24);
    return m;
}

struct AddOrder {
    CommonHeader hdr;
    std::uint64_t order_ref = 0;
    char buy_sell = 0;
    std::uint32_t shares = 0;
    Stock8 stock;
    std::uint32_t price = 0;  // Price (4)
};

inline AddOrder decode_add_order(const std::uint8_t* p) {
    AddOrder m;
    m.hdr = read_common(p);
    m.order_ref = be64(p + 11);
    m.buy_sell = static_cast<char>(p[19]);
    m.shares = be32(p + 20);
    m.stock.assign(p + 24);
    m.price = be32(p + 32);
    return m;
}

struct AddOrderMpid {
    AddOrder base;
    Mpid4 attribution;
};

inline AddOrderMpid decode_add_order_mpid(const std::uint8_t* p) {
    AddOrderMpid m;
    m.base = decode_add_order(p);
    m.attribution.assign(p + 36);
    return m;
}

struct OrderExecuted {
    CommonHeader hdr;
    std::uint64_t order_ref = 0;
    std::uint32_t executed_shares = 0;
    std::uint64_t match_number = 0;
};

inline OrderExecuted decode_order_executed(const std::uint8_t* p) {
    OrderExecuted m;
    m.hdr = read_common(p);
    m.order_ref = be64(p + 11);
    m.executed_shares = be32(p + 19);
    m.match_number = be64(p + 23);
    return m;
}

struct OrderExecutedWithPrice {
    OrderExecuted base;
    char printable = 0;
    std::uint32_t execution_price = 0;  // Price (4)
};

inline OrderExecutedWithPrice decode_order_executed_with_price(const std::uint8_t* p) {
    OrderExecutedWithPrice m;
    m.base = decode_order_executed(p);
    m.printable = static_cast<char>(p[31]);
    m.execution_price = be32(p + 32);
    return m;
}

struct OrderCancel {
    CommonHeader hdr;
    std::uint64_t order_ref = 0;
    std::uint32_t canceled_shares = 0;
};

inline OrderCancel decode_order_cancel(const std::uint8_t* p) {
    OrderCancel m;
    m.hdr = read_common(p);
    m.order_ref = be64(p + 11);
    m.canceled_shares = be32(p + 19);
    return m;
}

struct OrderDelete {
    CommonHeader hdr;
    std::uint64_t order_ref = 0;
};

inline OrderDelete decode_order_delete(const std::uint8_t* p) {
    OrderDelete m;
    m.hdr = read_common(p);
    m.order_ref = be64(p + 11);
    return m;
}

struct OrderReplace {
    CommonHeader hdr;
    std::uint64_t original_order_ref = 0;
    std::uint64_t new_order_ref = 0;
    std::uint32_t shares = 0;
    std::uint32_t price = 0;  // Price (4)
};

inline OrderReplace decode_order_replace(const std::uint8_t* p) {
    OrderReplace m;
    m.hdr = read_common(p);
    m.original_order_ref = be64(p + 11);
    m.new_order_ref = be64(p + 19);
    m.shares = be32(p + 27);
    m.price = be32(p + 31);
    return m;
}

struct Trade {
    CommonHeader hdr;
    std::uint64_t order_ref = 0;
    char buy_sell = 0;
    std::uint32_t shares = 0;
    Stock8 stock;
    std::uint32_t price = 0;  // Price (4)
    std::uint64_t match_number = 0;
};

inline Trade decode_trade(const std::uint8_t* p) {
    Trade m;
    m.hdr = read_common(p);
    m.order_ref = be64(p + 11);
    m.buy_sell = static_cast<char>(p[19]);
    m.shares = be32(p + 20);
    m.stock.assign(p + 24);
    m.price = be32(p + 32);
    m.match_number = be64(p + 36);
    return m;
}

struct CrossTrade {
    CommonHeader hdr;
    std::uint64_t shares = 0;
    Stock8 stock;
    std::uint32_t cross_price = 0;  // Price (4)
    std::uint64_t match_number = 0;
    char cross_type = 0;
};

inline CrossTrade decode_cross_trade(const std::uint8_t* p) {
    CrossTrade m;
    m.hdr = read_common(p);
    m.shares = be64(p + 11);
    m.stock.assign(p + 19);
    m.cross_price = be32(p + 27);
    m.match_number = be64(p + 31);
    m.cross_type = static_cast<char>(p[39]);
    return m;
}

struct BrokenTrade {
    CommonHeader hdr;
    std::uint64_t match_number = 0;
};

inline BrokenTrade decode_broken_trade(const std::uint8_t* p) {
    BrokenTrade m;
    m.hdr = read_common(p);
    m.match_number = be64(p + 11);
    return m;
}

struct Noii {
    CommonHeader hdr;
    std::uint64_t paired_shares = 0;
    std::uint64_t imbalance_shares = 0;
    char imbalance_direction = 0;
    Stock8 stock;
    std::uint32_t far_price = 0;
    std::uint32_t near_price = 0;
    std::uint32_t current_reference_price = 0;
    char cross_type = 0;
    char price_variation_indicator = 0;
};

inline Noii decode_noii(const std::uint8_t* p) {
    Noii m;
    m.hdr = read_common(p);
    m.paired_shares = be64(p + 11);
    m.imbalance_shares = be64(p + 19);
    m.imbalance_direction = static_cast<char>(p[27]);
    m.stock.assign(p + 28);
    m.far_price = be32(p + 36);
    m.near_price = be32(p + 40);
    m.current_reference_price = be32(p + 44);
    m.cross_type = static_cast<char>(p[48]);
    m.price_variation_indicator = static_cast<char>(p[49]);
    return m;
}

struct Rpii {
    CommonHeader hdr;
    Stock8 stock;
    char interest_flag = 0;
};

inline Rpii decode_rpii(const std::uint8_t* p) {
    Rpii m;
    m.hdr = read_common(p);
    m.stock.assign(p + 11);
    m.interest_flag = static_cast<char>(p[19]);
    return m;
}

}  // namespace itch
