#include "app/intro.hpp"

#include "app/files.hpp"
#include "machine/machine.hpp"

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

namespace enemy {
namespace {

std::filesystem::path with(const std::filesystem::path& file, const char* ending) {
    std::filesystem::path whole = file;
    whole += ending;
    return whole;
}

}  // namespace

Intro::Intro(const std::filesystem::path& file) : film_(FilmReader::open(with(file, ".film"))), packedSound_(readFile(with(file, ".ogg"))) {
    if (!packedSound_.empty()) {
        reader_ = stb_vorbis_open_memory(packedSound_.data(), static_cast<int>(packedSound_.size()), nullptr, nullptr);
    }
    if (reader_ != nullptr && static_cast<int>(stb_vorbis_get_info(reader_).sample_rate) != kSoundRate) {
        stb_vorbis_close(reader_);
        reader_ = nullptr;
    }
}

Intro::~Intro() {
    if (reader_ != nullptr) {
        stb_vorbis_close(reader_);
    }
}

bool Intro::next() { return film_ && film_->next(); }

std::span<const std::int16_t> Intro::sound(int stereo) {
    sound_.assign(static_cast<std::size_t>(2 * kSoundRate / film_->rate()), 0);
    if (reader_ == nullptr) {
        return sound_;
    }
    stb_vorbis_get_samples_short_interleaved(reader_, 2, sound_.data(), static_cast<int>(sound_.size()));
    for (std::size_t i = 0; i + 1 < sound_.size(); i += 2) {
        const int left = sound_[i], right = sound_[i + 1];
        sound_[i] = static_cast<std::int16_t>((left * (100 + stereo) + right * (100 - stereo)) / 200);
        sound_[i + 1] = static_cast<std::int16_t>((right * (100 + stereo) + left * (100 - stereo)) / 200);
    }
    return sound_;
}

}  // namespace enemy
