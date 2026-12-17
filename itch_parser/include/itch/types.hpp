#pragma once

#include <array>
#include <cstdint>
#include <cstring>
#include <string>

namespace itch {

// Alpha fields are left-justified ASCII, space-padded on the right.
template <std::size_t N>
struct Alpha {
    std::array<char, N> raw{};

    void assign(const std::uint8_t* p) {
        std::memcpy(raw.data(), p, N);
    }

    // Trim trailing spaces for display / lookup.
    std::string str() const {
        std::size_t n = N;
        while (n > 0 && raw[n - 1] == ' ') {
            --n;
        }
        return std::string(raw.data(), n);
    }
};

using Stock8 = Alpha<8>;
using Mpid4 = Alpha<4>;
using Reason4 = Alpha<4>;
using IssueSubType2 = Alpha<2>;

// Price (4): uint32 with 4 implied decimal places.
inline double price4(std::uint32_t raw) {
    return static_cast<double>(raw) / 10000.0;
}

// Price (8): uint64 with 8 implied decimal places (MWCB levels).
inline double price8(std::uint64_t raw) {
    return static_cast<double>(raw) / 100000000.0;
}

}  // namespace itch
