// Whole files at once.
#pragma once

#include "machine/machine.hpp"

#include <filesystem>
#include <span>
#include <string>

namespace enemy {

[[nodiscard]] Bytes readFile(const std::filesystem::path& file);  // empty on failure
// Replaces the file only after everything has been written.
[[nodiscard]] bool writeFile(const std::filesystem::path& file, std::span<const std::uint8_t> data);
[[nodiscard]] std::uint32_t checksum(std::span<const std::uint8_t> data);  // CRC-32
[[nodiscard]] std::string utf8(const std::filesystem::path& path);

}  // namespace enemy
