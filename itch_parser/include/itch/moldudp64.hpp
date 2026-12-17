#pragma once

#include "endian.hpp"
#include "types.hpp"

#include <cstddef>
#include <cstdint>

namespace itch {
namespace moldudp64 {

// MoldUDP64 (used by TotalView-ITCH 5.0 over UDP multicast).
// Note: the moldudp.pdf in this repo describes the older MoldUDP (little-endian,
// 4-byte sequence). MoldUDP64 uses big-endian fields and an 8-byte sequence number.
//
// Downstream packet header (20 bytes):
//   Session          10  Alpha (space-padded)
//   Sequence Number   8  Integer BE  (first message seq in packet)
//   Message Count     2  Integer BE  (0 = heartbeat, 0xFFFF = end of session)
// Then MessageCount blocks of: Message Length (2 BE) + Message Data.

constexpr std::size_t kHeaderSize = 20;
constexpr std::uint16_t kHeartbeat = 0;
constexpr std::uint16_t kEndOfSession = 0xFFFF;

struct PacketHeader {
    Alpha<10> session;
    std::uint64_t sequence = 0;
    std::uint16_t message_count = 0;
};

inline bool parse_header(const std::uint8_t* data, std::size_t size, PacketHeader& out) {
    if (size < kHeaderSize) {
        return false;
    }
    out.session.assign(data);
    out.sequence = be64(data + 10);
    out.message_count = be16(data + 18);
    return true;
}

// Invoke handler(const uint8_t* payload, uint16_t len, uint64_t seq) for each message.
// Returns number of messages delivered, or 0 on malformed packet.
template <typename Fn>
std::uint16_t foreach_message(const std::uint8_t* data, std::size_t size, Fn&& fn) {
    PacketHeader hdr;
    if (!parse_header(data, size, hdr)) {
        return 0;
    }
    if (hdr.message_count == kHeartbeat || hdr.message_count == kEndOfSession) {
        return 0;
    }

    std::size_t off = kHeaderSize;
    std::uint64_t seq = hdr.sequence;
    for (std::uint16_t i = 0; i < hdr.message_count; ++i) {
        if (off + 2 > size) {
            return i;
        }
        const std::uint16_t msg_len = be16(data + off);
        off += 2;
        if (off + msg_len > size) {
            return i;
        }
        fn(data + off, msg_len, seq);
        off += msg_len;
        ++seq;
    }
    return hdr.message_count;
}

}  // namespace moldudp64
}  // namespace itch
