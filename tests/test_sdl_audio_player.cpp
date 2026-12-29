#include <catch2/catch_test_macros.hpp>

#include "retronomicon/audio/sdl_audio_player.h"

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

namespace {

// Half a second of silence, so the tests need no asset files.
class WavFile {
public:
    WavFile() : m_path(std::filesystem::temp_directory_path() /
                       ("retronomicon-" + std::to_string(std::random_device{}()) + ".wav")) {
        constexpr std::uint32_t rate = 22050, dataSize = rate; // 16-bit mono
        std::ofstream output(m_path, std::ios::binary);
        const auto write = [&](std::uint32_t value, int bytes) {
            for (int i = 0; i < bytes; ++i) output.put(static_cast<char>(value >> (8 * i)));
        };
        output << "RIFF"; write(36 + dataSize, 4); output << "WAVEfmt ";
        write(16, 4); write(1, 2); write(1, 2); write(rate, 4); write(rate * 2, 4); write(2, 2); write(16, 2);
        output << "data"; write(dataSize, 4);
        output << std::string(dataSize, '\0');
    }
    ~WavFile() { std::filesystem::remove(m_path); }
    std::string path() const { return m_path.string(); }

private:
    std::filesystem::path m_path;
};

struct Fixture {
    Fixture() {
        // The dummy driver needs no sound card.
        SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
        REQUIRE(player.init());
    }
    WavFile first, second;
    retronomicon::sdl::audio::SDLAudioPlayer player;
};

} // namespace

TEST_CASE_METHOD(Fixture, "Switching and replaying music frees the previous track", "[audio]") {
    constexpr int rounds = 50;
    player.playMusic(first.path());
    const int before = SDL_GetNumAllocations();

    for (int i = 0; i < rounds; ++i) {
        player.playMusic(second.path());
        player.playMusic(first.path());
        player.playMusic(first.path());
    }

    REQUIRE(player.isMusicPlaying());
    // A leaked track holds several allocations, so even one per round exceeds this.
    REQUIRE(SDL_GetNumAllocations() - before < rounds);
}

TEST_CASE_METHOD(Fixture, "Music that fails to load leaves the current track playing", "[audio]") {
    player.playMusic(first.path());
    player.playMusic("missing.wav");
    REQUIRE(player.isMusicPlaying());

    player.stopMusic();
    REQUIRE_FALSE(player.isMusicPlaying());
    player.playMusic(second.path());
    REQUIRE(player.isMusicPlaying());
}

TEST_CASE_METHOD(Fixture, "Shutdown frees music once and can be repeated", "[audio]") {
    player.playMusic(first.path());
    player.shutdown();
    REQUIRE_FALSE(player.isMusicPlaying());
    player.shutdown();
    // The destructor shuts down again.
}

TEST_CASE_METHOD(Fixture, "Sound effects start within two frames", "[audio]") {
    // The mixer prepares one buffer at a time, so a new sound waits for up to a whole one.
    static std::atomic<int> bufferBytes;
    bufferBytes = 0;
    Mix_SetPostMix([](void*, Uint8*, int length) { bufferBytes = length; }, nullptr);
    for (int i = 0; i < 200 && bufferBytes == 0; ++i) SDL_Delay(5);
    Mix_SetPostMix(nullptr, nullptr);

    int rate = 0, channels = 0;
    Uint16 format = 0;
    REQUIRE(Mix_QuerySpec(&rate, &format, &channels) > 0);
    const int bytesPerSecond = rate * channels * SDL_AUDIO_BITSIZE(format) / 8;
    REQUIRE(bufferBytes > 0);
    REQUIRE(bufferBytes * 1000.0 / bytesPerSecond < 2 * 1000.0 / 60);
}
