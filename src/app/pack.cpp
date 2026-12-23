#include "app/pack.hpp"

#include <zlib.h>

extern "C" {
#include <LzmaDec.h>
#include <LzmaEnc.h>
}

#include <cstdlib>
#include <stdexcept>

namespace enemy {
namespace {

const ISzAlloc kAllocator{[](ISzAllocPtr, std::size_t size) { return std::malloc(size); }, [](ISzAllocPtr, void* address) { std::free(address); }};

[[noreturn]] void failed() { throw std::runtime_error("The data could not be packed."); }

}  // namespace

std::vector<std::uint8_t> packFast(std::span<const std::uint8_t> data) {
    z_stream stream{};
    if (deflateInit(&stream, 1) != Z_OK) {
        failed();
    }
    std::vector<std::uint8_t> packed(deflateBound(&stream, static_cast<uLong>(data.size())));
    stream.next_in = const_cast<Bytef*>(data.data());
    stream.avail_in = static_cast<uInt>(data.size());
    stream.next_out = packed.data();
    stream.avail_out = static_cast<uInt>(packed.size());
    const int result = deflate(&stream, Z_FINISH);
    packed.resize(stream.total_out);
    deflateEnd(&stream);
    if (result != Z_STREAM_END) {
        failed();
    }
    return packed;
}

std::vector<std::uint8_t> unpackFast(std::span<const std::uint8_t> packed, std::size_t length) {
    z_stream stream{};
    if (inflateInit(&stream) != Z_OK) {
        return {};
    }
    std::vector<std::uint8_t> data(length);
    stream.next_in = const_cast<Bytef*>(packed.data());
    stream.avail_in = static_cast<uInt>(packed.size());
    stream.next_out = data.data();
    stream.avail_out = static_cast<uInt>(data.size());
    const int result = inflate(&stream, Z_FINISH);
    const bool good = result == Z_STREAM_END && stream.total_out == length;
    inflateEnd(&stream);
    if (!good) {
        data.clear();
    }
    return data;
}

std::vector<std::uint8_t> packSmall(std::span<const std::uint8_t> data) {
    CLzmaEncProps options;
    LzmaEncProps_Init(&options);
    options.level = 9;
    options.dictSize = 1U << 23U;
    options.numThreads = 1;
    SizeT length = data.size() + data.size() / 2 + 1024;
    SizeT head = LZMA_PROPS_SIZE;
    std::vector<std::uint8_t> packed(LZMA_PROPS_SIZE + length);
    if (LzmaEncode(packed.data() + LZMA_PROPS_SIZE, &length, data.data(), data.size(), &options, packed.data(), &head, 0, nullptr, &kAllocator, &kAllocator) != SZ_OK) {
        failed();
    }
    packed.resize(LZMA_PROPS_SIZE + length);
    return packed;
}

std::vector<std::uint8_t> unpackSmall(std::span<const std::uint8_t> packed, std::size_t length) {
    if (packed.size() < LZMA_PROPS_SIZE) {
        return {};
    }
    std::vector<std::uint8_t> data(length);
    SizeT got = length;
    SizeT read = packed.size() - LZMA_PROPS_SIZE;
    ELzmaStatus status = LZMA_STATUS_NOT_SPECIFIED;
    if (LzmaDecode(data.data(), &got, packed.data() + LZMA_PROPS_SIZE, &read, packed.data(), LZMA_PROPS_SIZE, LZMA_FINISH_END, &status, &kAllocator) != SZ_OK ||
        got != length) {
        data.clear();
    }
    return data;
}

}  // namespace enemy
