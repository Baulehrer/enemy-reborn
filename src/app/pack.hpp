// Packing with what comes with the core: zlib for quick things, LZMA where size counts.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace enemy {

[[nodiscard]] std::vector<std::uint8_t> packFast(std::span<const std::uint8_t> data);
[[nodiscard]] std::vector<std::uint8_t> packSmall(std::span<const std::uint8_t> data);
// Both are empty if the data is damaged or does not have the expected length.
[[nodiscard]] std::vector<std::uint8_t> unpackFast(std::span<const std::uint8_t> packed, std::size_t length);
[[nodiscard]] std::vector<std::uint8_t> unpackSmall(std::span<const std::uint8_t> packed, std::size_t length);

}  // namespace enemy
