#include "itch_parser.hpp"
#include "itch/vwap.hpp"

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

// nasdaq.docx: on each trade, display running VWAP per stock.
struct VwapHandler {
    itch::VwapEngine engine;
    bool quiet = false;
    bool strict = false;
    std::uint64_t print_limit = static_cast<std::uint64_t>(-1);  // unlimited
    std::uint64_t printed = 0;
    std::uint64_t errors = 0;
    bool truncated_eof = false;
    std::uint64_t messages = 0;

    void emit(std::uint64_t ts_ns,
              char msg_type,
              const std::string& stock,
              std::uint32_t trade_shares,
              std::uint32_t trade_price_raw,
              const itch::VwapEngine::Stats& stats) {
        if (quiet) {
            return;
        }
        if (printed >= print_limit) {
            return;
        }
        ++printed;
        std::printf("VWAP %c  stock=%-8s  trade=%u@%.4f  running_vwap=%.4f  volume=%llu  t=%s\n",
                    msg_type,
                    stock.c_str(),
                    trade_shares,
                    itch::price4(trade_price_raw),
                    stats.vwap(),
                    static_cast<unsigned long long>(stats.volume),
                    fmt_ts(ts_ns).c_str());
    }

    void on_add_order(const itch::AddOrder& m) { engine.on_add_order(m); }
    void on_add_order_mpid(const itch::AddOrderMpid& m) { engine.on_add_order_mpid(m); }
    void on_order_cancel(const itch::OrderCancel& m) { engine.on_order_cancel(m); }
    void on_order_delete(const itch::OrderDelete& m) { engine.on_order_delete(m); }
    void on_order_replace(const itch::OrderReplace& m) { engine.on_order_replace(m); }

    void on_order_executed(const itch::OrderExecuted& m) {
        std::string stock;
        itch::VwapEngine::Stats st;
        auto it = engine.orders.find(m.order_ref);
        const std::uint32_t px = (it == engine.orders.end()) ? 0 : it->second.price;
        if (engine.on_order_executed(m, stock, st)) {
            emit(m.hdr.timestamp_ns, 'E', stock, m.executed_shares, px, st);
        }
    }

    void on_order_executed_with_price(const itch::OrderExecutedWithPrice& m) {
        std::string stock;
        itch::VwapEngine::Stats st;
        if (engine.on_order_executed_with_price(m, stock, st)) {
            emit(m.base.hdr.timestamp_ns, 'C', stock, m.base.executed_shares, m.execution_price, st);
        }
    }

    void on_trade(const itch::Trade& m) {
        std::string stock;
        itch::VwapEngine::Stats st;
        if (engine.on_trade(m, stock, st)) {
            emit(m.hdr.timestamp_ns, 'P', stock, m.shares, m.price, st);
        }
    }

    void on_cross_trade(const itch::CrossTrade& m) {
        std::string stock;
        itch::VwapEngine::Stats st;
        if (engine.on_cross_trade(m, stock, st)) {
            const std::uint32_t qty =
                m.shares > 0xFFFFFFFFull ? 0xFFFFFFFFu : static_cast<std::uint32_t>(m.shares);
            emit(m.hdr.timestamp_ns, 'Q', stock, qty, m.cross_price, st);
        }
    }

    void on_error(const std::string& what) {
        ++errors;
        std::cerr << "error: " << what << "\n";
    }

    void on_truncated(const itch::ParseFileResult& r) {
        truncated_eof = true;
        std::cerr << "warning: file truncated at EOF offset " << r.truncate_offset
                  << " (need " << r.truncate_need << " payload bytes, have "
                  << r.truncate_have << "); "
                  << r.messages << " complete message(s) parsed\n";
        if (strict) {
            ++errors;
        }
    }

    void print_summary() const {
        std::cout << "\n--- VWAP summary ---\n"
                  << "  messages parsed: " << messages << "\n"
                  << "  trades applied: " << engine.trade_count << "\n"
                  << "  symbols: " << engine.by_stock.size() << "\n"
                  << "  open orders: " << engine.orders.size() << "\n"
                  << "  missing order refs: " << engine.missing_orders << "\n"
                  << "  skipped non-printable C: " << engine.skipped_nonprintable << "\n";
        if (truncated_eof) {
            std::cout << "  truncated EOF: yes"
                      << (strict ? " (strict)" : " (ignored)") << "\n";
        }
        if (errors) {
            std::cout << "  parse errors: " << errors << "\n";
        }
        if (!quiet && !engine.by_stock.empty()) {
            std::cout << "\nFinal VWAP by stock:\n";
            for (const auto& kv : engine.by_stock) {
                std::printf("  %-8s  vwap=%.4f  volume=%llu\n",
                            kv.first.c_str(),
                            kv.second.vwap(),
                            static_cast<unsigned long long>(kv.second.volume));
            }
        }
    }
};

struct DumpHandler {
    bool verbose = false;
    bool strict = false;
    std::uint64_t counts[256] = {};
    std::uint64_t printed = 0;
    std::uint64_t max_print = 20;
    std::uint64_t errors = 0;
    bool truncated_eof = false;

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
                  << " stock=" << m.stock.str() << "\n";
    }
    void on_stock_trading_action(const itch::StockTradingAction& m) {
        bump('H');
        if (!want_print()) return;
        ++printed;
        std::cout << "H TradingAction stock=" << m.stock.str()
                  << " state=" << m.trading_state << "\n";
    }
    void on_reg_sho(const itch::RegSho& m) {
        bump('Y');
        if (!want_print()) return;
        ++printed;
        std::cout << "Y RegSHO stock=" << m.stock.str()
                  << " action=" << m.reg_sho_action << "\n";
    }
    void on_add_order(const itch::AddOrder& m) {
        bump('A');
        if (!want_print()) return;
        ++printed;
        std::cout << "A AddOrder ref=" << m.order_ref << " " << m.stock.str()
                  << " @" << itch::price4(m.price) << "\n";
    }
    void on_add_order_mpid(const itch::AddOrderMpid& m) {
        bump('F');
        if (!want_print()) return;
        ++printed;
        std::cout << "F AddOrderMPID " << m.base.stock.str() << "\n";
    }
    void on_order_executed(const itch::OrderExecuted& m) {
        bump('E');
        if (!want_print()) return;
        ++printed;
        std::cout << "E Executed ref=" << m.order_ref << " shares=" << m.executed_shares << "\n";
    }
    void on_order_executed_with_price(const itch::OrderExecutedWithPrice& m) {
        bump('C');
        if (!want_print()) return;
        ++printed;
        std::cout << "C ExecutedPx ref=" << m.base.order_ref
                  << " @" << itch::price4(m.execution_price) << "\n";
    }
    void on_order_cancel(const itch::OrderCancel& m) {
        bump('X');
        if (!want_print()) return;
        ++printed;
        std::cout << "X Cancel ref=" << m.order_ref << "\n";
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
        std::cout << "U Replace " << m.original_order_ref << "->" << m.new_order_ref << "\n";
    }
    void on_trade(const itch::Trade& m) {
        bump('P');
        if (!want_print()) return;
        ++printed;
        std::cout << "P Trade " << m.shares << " " << m.stock.str()
                  << " @" << itch::price4(m.price) << "\n";
    }
    void on_cross_trade(const itch::CrossTrade& m) {
        bump('Q');
        if (!want_print()) return;
        ++printed;
        std::cout << "Q Cross " << m.shares << " " << m.stock.str()
                  << " @" << itch::price4(m.cross_price) << "\n";
    }
    void on_broken_trade(const itch::BrokenTrade& m) {
        bump('B');
        if (!want_print()) return;
        ++printed;
        std::cout << "B Broken match=" << m.match_number << "\n";
    }
    void on_market_participant_position(const itch::MarketParticipantPosition&) { bump('L'); }
    void on_mwcb_decline(const itch::MwcbDecline&) { bump('V'); }
    void on_mwcb_status(const itch::MwcbStatus&) { bump('W'); }
    void on_ipo_quoting(const itch::IpoQuotingPeriod&) { bump('K'); }
    void on_noii(const itch::Noii&) { bump('I'); }
    void on_rpii(const itch::Rpii&) { bump('N'); }

    void on_unknown(char type, const std::uint8_t*, std::size_t len) {
        bump(type);
        ++errors;
        std::cerr << "unknown type='" << type << "' len=" << len << "\n";
    }
    void on_error(const std::string& what) {
        ++errors;
        std::cerr << "error: " << what << "\n";
    }

    void on_truncated(const itch::ParseFileResult& r) {
        truncated_eof = true;
        std::cerr << "warning: file truncated at EOF offset " << r.truncate_offset
                  << " (need " << r.truncate_need << " payload bytes, have "
                  << r.truncate_have << "); "
                  << r.messages << " complete message(s) parsed\n";
        if (strict) {
            ++errors;
        }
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
        if (truncated_eof) {
            std::cout << "  truncated EOF: yes"
                      << (strict ? " (strict)" : " (ignored)") << "\n";
        }
        if (errors) {
            std::cout << "  errors: " << errors << "\n";
        }
    }
};

void usage(const char* argv0) {
    std::cerr
        << "Usage: " << argv0 << " [options] <itch_file>\n"
        << "  Default: parse ITCH 5.0 and print running VWAP on each trade.\n"
        << "Options:\n"
        << "  --dump            Dump decoded messages instead of VWAP\n"
        << "  --quiet           VWAP mode: summary only (no per-trade lines)\n"
        << "  --limit N         Max lines to print (VWAP or dump)\n"
        << "  --strict          Treat truncated EOF as an error (default: warn only)\n"
        << "  -v, --verbose     Dump mode: print all messages\n"
        << "  -h, --help        Show help\n";
}

}  // namespace

int main(int argc, char** argv) {
    const char* path = nullptr;
    bool dump_mode = false;
    bool quiet = false;
    bool verbose = false;
    bool strict = false;
    std::uint64_t limit = static_cast<std::uint64_t>(-1);
    bool limit_set = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--dump") {
            dump_mode = true;
        } else if (arg == "--quiet") {
            quiet = true;
        } else if (arg == "--strict") {
            strict = true;
        } else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (arg == "--limit" && i + 1 < argc) {
            limit = static_cast<std::uint64_t>(std::strtoull(argv[++i], nullptr, 10));
            limit_set = true;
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

        if (dump_mode) {
            DumpHandler handler;
            handler.verbose = verbose;
            handler.strict = strict;
            if (limit_set) {
                handler.max_print = limit;
            } else if (!verbose) {
                handler.max_print = 20;
            }
            itch::Parser<DumpHandler> parser(handler);
            const itch::ParseFileResult r = parser.parse_file_buffer(buf.data(), buf.size());
            handler.print_summary(r.messages);
            return handler.errors ? 2 : 0;
        }

        VwapHandler handler;
        handler.quiet = quiet;
        handler.strict = strict;
        if (limit_set) {
            handler.print_limit = limit;
        }
        itch::Parser<VwapHandler> parser(handler);
        const itch::ParseFileResult r = parser.parse_file_buffer(buf.data(), buf.size());
        handler.messages = r.messages;
        handler.print_summary();
        return handler.errors ? 2 : 0;
    } catch (const std::exception& ex) {
        std::cerr << "fatal: " << ex.what() << "\n";
        return 1;
    }
}
