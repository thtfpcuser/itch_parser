#include "itch_parser.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

std::string fmt_ts(std::uint64_t ns) {
    const std::uint64_t total_sec = ns / 1000000000ULL;
    const std::uint64_t rem_ns = ns % 1000000000ULL;
    const std::uint64_t h = total_sec / 3600ULL;
    const std::uint64_t m = (total_sec % 3600ULL) / 60ULL;
    const std::uint64_t s = total_sec % 60ULL;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%02llu:%02llu:%02llu.%09llu",
                  static_cast<unsigned long long>(h),
                  static_cast<unsigned long long>(m),
                  static_cast<unsigned long long>(s),
                  static_cast<unsigned long long>(rem_ns));
    return buf;
}

struct PrintHandler {
    bool verbose = false;
    std::uint64_t counts[256] = {};
    std::uint64_t printed = 0;
    std::uint64_t max_print = 20;
    std::uint64_t errors = 0;

    void bump(char t) { ++counts[static_cast<unsigned char>(t)]; }

    bool want_print() const { return verbose || printed < max_print; }

    void on_system_event(const itch::SystemEvent& m) {
        bump('S');
        if (!want_print()) return;
        ++printed;
        std::cout << "S SystemEvent ts=" << fmt_ts(m.hdr.timestamp_ns)
                  << " code=" << m.event_code << "\n";
    }

    void on_stock_directory(const itch::StockDirectory& m) {
        bump('R');
        if (!want_print()) return;
        ++printed;
        std::cout << "R StockDirectory locate=" << m.hdr.stock_locate
                  << " stock=" << m.stock.str()
                  << " mkt=" << m.market_category
                  << " fsi=" << m.financial_status
                  << " lot=" << m.round_lot_size << "\n";
    }

    void on_stock_trading_action(const itch::StockTradingAction& m) {
        bump('H');
        if (!want_print()) return;
        ++printed;
        std::cout << "H TradingAction stock=" << m.stock.str()
                  << " state=" << m.trading_state
                  << " reason=" << m.reason.str() << "\n";
    }

    void on_reg_sho(const itch::RegSho& m) {
        bump('Y');
        if (!want_print()) return;
        ++printed;
        std::cout << "Y RegSHO stock=" << m.stock.str()
                  << " action=" << m.reg_sho_action << "\n";
    }

    void on_market_participant_position(const itch::MarketParticipantPosition& m) {
        bump('L');
        if (!want_print()) return;
        ++printed;
        std::cout << "L Participant mpid=" << m.mpid.str()
                  << " stock=" << m.stock.str()
                  << " pmm=" << m.primary_market_maker
                  << " state=" << m.market_participant_state << "\n";
    }

    void on_mwcb_decline(const itch::MwcbDecline& m) {
        bump('V');
        if (!want_print()) return;
        ++printed;
        std::cout << "V MWCBDecline L1=" << itch::price8(m.level1)
                  << " L2=" << itch::price8(m.level2)
                  << " L3=" << itch::price8(m.level3) << "\n";
    }

    void on_mwcb_status(const itch::MwcbStatus& m) {
        bump('W');
        if (!want_print()) return;
        ++printed;
        std::cout << "W MWCBStatus level=" << m.breached_level << "\n";
    }

    void on_ipo_quoting(const itch::IpoQuotingPeriod& m) {
        bump('K');
        if (!want_print()) return;
        ++printed;
        std::cout << "K IPO stock=" << m.stock.str()
                  << " release_s=" << m.ipo_quotation_release_time
                  << " qual=" << m.ipo_quotation_release_qualifier
                  << " price=" << itch::price4(m.ipo_price) << "\n";
    }

    void on_add_order(const itch::AddOrder& m) {
        bump('A');
        if (!want_print()) return;
        ++printed;
        std::cout << "A AddOrder ref=" << m.order_ref
                  << " " << m.buy_sell << " " << m.shares
                  << " " << m.stock.str()
                  << " @" << itch::price4(m.price) << "\n";
    }

    void on_add_order_mpid(const itch::AddOrderMpid& m) {
        bump('F');
        if (!want_print()) return;
        ++printed;
        std::cout << "F AddOrderMPID ref=" << m.base.order_ref
                  << " " << m.base.buy_sell << " " << m.base.shares
                  << " " << m.base.stock.str()
                  << " @" << itch::price4(m.base.price)
                  << " mpid=" << m.attribution.str() << "\n";
    }

    void on_order_executed(const itch::OrderExecuted& m) {
        bump('E');
        if (!want_print()) return;
        ++printed;
        std::cout << "E Executed ref=" << m.order_ref
                  << " shares=" << m.executed_shares
                  << " match=" << m.match_number << "\n";
    }

    void on_order_executed_with_price(const itch::OrderExecutedWithPrice& m) {
        bump('C');
        if (!want_print()) return;
        ++printed;
        std::cout << "C ExecutedPx ref=" << m.base.order_ref
                  << " shares=" << m.base.executed_shares
                  << " @" << itch::price4(m.execution_price)
                  << " printable=" << m.printable << "\n";
    }

    void on_order_cancel(const itch::OrderCancel& m) {
        bump('X');
        if (!want_print()) return;
        ++printed;
        std::cout << "X Cancel ref=" << m.order_ref
                  << " shares=" << m.canceled_shares << "\n";
    }

    void on_order_delete(const itch::OrderDelete& m) {
        bump('D');
        if (!want_print()) return;
        ++printed;
        std::cout << "D Delete ref=" << m.order_ref << "\n";
    }

    void on_order_replace(const itch::OrderReplace& m) {
        bump('U');
        if (!want_print()) return;
        ++printed;
        std::cout << "U Replace " << m.original_order_ref << "->" << m.new_order_ref
                  << " shares=" << m.shares
                  << " @" << itch::price4(m.price) << "\n";
    }

    void on_trade(const itch::Trade& m) {
        bump('P');
        if (!want_print()) return;
        ++printed;
        std::cout << "P Trade " << m.shares << " " << m.stock.str()
                  << " @" << itch::price4(m.price)
                  << " match=" << m.match_number << "\n";
    }

    void on_cross_trade(const itch::CrossTrade& m) {
        bump('Q');
        if (!want_print()) return;
        ++printed;
        std::cout << "Q Cross " << m.shares << " " << m.stock.str()
                  << " @" << itch::price4(m.cross_price)
                  << " type=" << m.cross_type << "\n";
    }

    void on_broken_trade(const itch::BrokenTrade& m) {
        bump('B');
        if (!want_print()) return;
        ++printed;
        std::cout << "B Broken match=" << m.match_number << "\n";
    }

    void on_noii(const itch::Noii& m) {
        bump('I');
        if (!want_print()) return;
        ++printed;
        std::cout << "I NOII " << m.stock.str()
                  << " paired=" << m.paired_shares
                  << " imb=" << m.imbalance_shares
                  << " dir=" << m.imbalance_direction
                  << " ref=" << itch::price4(m.current_reference_price) << "\n";
    }

    void on_rpii(const itch::Rpii& m) {
        bump('N');
        if (!want_print()) return;
        ++printed;
        std::cout << "N RPII " << m.stock.str()
                  << " flag=" << m.interest_flag << "\n";
    }

    void on_unknown(char type, const std::uint8_t*, std::size_t len) {
        bump(type);
        ++errors;
        std::cerr << "unknown type='" << type << "' len=" << len << "\n";
    }

    void on_error(const std::string& what) {
        ++errors;
        std::cerr << "error: " << what << "\n";
    }

    void print_summary(std::uint64_t total) const {
        std::cout << "\n--- summary: " << total << " messages ---\n";
        const char* order = "SRHYLVWKAFECXDUPQBIN";
        for (const char* p = order; *p; ++p) {
            const std::uint64_t c = counts[static_cast<unsigned char>(*p)];
            if (c) {
                std::cout << "  " << *p << ": " << c << "\n";
            }
        }
        if (errors) {
            std::cout << "  errors: " << errors << "\n";
        }
    }
};

void usage(const char* argv0) {
    std::cerr
        << "Usage: " << argv0 << " [--verbose|-v] [--limit N] <itch_file>\n"
        << "  Parses a Nasdaq ITCH 5.0 daily binary file\n"
        << "  (uint16 BE length + payload per message).\n";
}

}  // namespace

int main(int argc, char** argv) {
    const char* path = nullptr;
    PrintHandler handler;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            handler.verbose = true;
            handler.max_print = static_cast<std::uint64_t>(-1);
        } else if (arg == "--limit" && i + 1 < argc) {
            handler.max_print = static_cast<std::uint64_t>(std::strtoull(argv[++i], nullptr, 10));
        } else if (arg == "-h" || arg == "--help") {
            usage(argv[0]);
            return 0;
        } else if (arg[0] == '-') {
            std::cerr << "unknown option: " << arg << "\n";
            usage(argv[0]);
            return 1;
        } else {
            path = argv[i];
        }
    }

    if (!path) {
        usage(argv[0]);
        return 1;
    }

    try {
        const std::vector<std::uint8_t> buf = itch::load_file(path);
        itch::Parser<PrintHandler> parser(handler);
        const std::uint64_t n = parser.parse_file_buffer(buf.data(), buf.size());
        handler.print_summary(n);
        return handler.errors ? 2 : 0;
    } catch (const std::exception& ex) {
        std::cerr << "fatal: " << ex.what() << "\n";
        return 1;
    }
}
