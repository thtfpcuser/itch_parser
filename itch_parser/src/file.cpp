#include "itch/file.hpp"
#include "itch/messages.hpp"

#include <fstream>
#include <stdexcept>

namespace itch {

std::vector<std::uint8_t> load_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("cannot open file: " + path);
    }

    in.seekg(0, std::ios::end);
    const std::streamoff sz = in.tellg();
    in.seekg(0, std::ios::beg);
    if (sz < 0) {
        throw std::runtime_error("cannot determine size of: " + path);
    }

    std::vector<std::uint8_t> buf(static_cast<std::size_t>(sz));
    if (!buf.empty()) {
        in.read(reinterpret_cast<char*>(buf.data()),
                static_cast<std::streamsize>(buf.size()));
        if (!in) {
            throw std::runtime_error("failed to read file: " + path);
        }
    }
    return buf;
}

std::size_t expected_message_size(char message_type) {
    switch (message_type) {
        case 'S': return size::SystemEvent;
        case 'R': return size::StockDirectory;
        case 'H': return size::StockTradingAction;
        case 'Y': return size::RegSho;
        case 'L': return size::MarketParticipantPosition;
        case 'V': return size::MwcbDecline;
        case 'W': return size::MwcbStatus;
        case 'K': return size::IpoQuoting;
        case 'A': return size::AddOrder;
        case 'F': return size::AddOrderMpid;
        case 'E': return size::OrderExecuted;
        case 'C': return size::OrderExecutedWithPrice;
        case 'X': return size::OrderCancel;
        case 'D': return size::OrderDelete;
        case 'U': return size::OrderReplace;
        case 'P': return size::Trade;
        case 'Q': return size::CrossTrade;
        case 'B': return size::BrokenTrade;
        case 'I': return size::Noii;
        case 'N': return size::Rpii;
        default:  return 0;
    }
}

}  // namespace itch
