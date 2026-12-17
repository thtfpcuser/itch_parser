#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace itch {

// Load an entire binary file into memory. Throws std::runtime_error on failure.
std::vector<std::uint8_t> load_file(const std::string& path);

// Expected ITCH 5.0 payload size for a message type, or 0 if unknown.
std::size_t expected_message_size(char message_type);

}  // namespace itch
