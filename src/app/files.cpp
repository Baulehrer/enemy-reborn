#include "app/files.hpp"

#include <zlib.h>

#include <fstream>
#include <iterator>
#include <system_error>

namespace enemy {

Bytes readFile(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    return in ? Bytes(std::istreambuf_iterator<char>(in), {}) : Bytes{};
}

bool writeFile(const std::filesystem::path& file, std::span<const std::uint8_t> data) {
    std::error_code error;
    std::filesystem::create_directories(file.parent_path(), error);
    std::filesystem::path fresh = file;
    fresh += ".new";
    {
        std::ofstream out(fresh, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        out.flush();
        if (!out) {
            return false;
        }
    }
    std::filesystem::rename(fresh, file, error);
    return !error;
}

std::uint32_t checksum(std::span<const std::uint8_t> data) {
    return static_cast<std::uint32_t>(crc32(crc32(0, nullptr, 0), data.data(), static_cast<uInt>(data.size())));
}

std::string utf8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}

}  // namespace enemy
