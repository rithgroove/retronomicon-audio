#include <catch2/catch_test_macros.hpp>

#include "retronomicon/audio/openal_audio_player.h"

#include <AL/alext.h>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <thread>
#include <vector>

namespace {

constexpr auto music = TEST_SOUND_DIR "music/background_music.ogg";
constexpr auto shortClip = TEST_SOUND_DIR "foley/funny_swish.ogg";

// Select the null driver before OpenAL Soft initializes its backend list.
struct Headless {
    Headless() {
#ifdef _WIN32
        REQUIRE(_putenv_s("ALSOFT_DRIVERS", "null") == 0);
#else
        REQUIRE(setenv("ALSOFT_DRIVERS", "null", 1) == 0);
#endif
    }
};

struct PlayerFixture : Headless {
    retronomicon::opengl::audio::OpenALAudioPlayer player;
    PlayerFixture() { REQUIRE(player.init()); }
};

struct LoopbackFixture : Headless {
    ALCdevice* device = alcLoopbackOpenDeviceSOFT(nullptr);
    ALCcontext* context = nullptr;

    ~LoopbackFixture() {
        alcMakeContextCurrent(nullptr);
        if (context) alcDestroyContext(context);
        if (device) alcCloseDevice(device);
    }
};

} // namespace

TEST_CASE_METHOD(LoopbackFixture, "OpenAL renders non-silent Ogg samples on successive loops", "[audio]") {
    REQUIRE(device);
    const ALCint attributes[] = {
        ALC_FREQUENCY, 24000, ALC_FORMAT_CHANNELS_SOFT, ALC_STEREO_SOFT,
        ALC_FORMAT_TYPE_SOFT, ALC_SHORT_SOFT, 0
    };
    context = alcCreateContext(device, attributes);
    REQUIRE(context);
    REQUIRE(alcMakeContextCurrent(context));

    retronomicon::opengl::asset::OpenALMusicAsset track(shortClip);
    REQUIRE(track.load());
    REQUIRE(track.isLoaded());
    ALint bytes = 0;
    alGetBufferi(track.getBuffer(), AL_SIZE, &bytes);
    REQUIRE(bytes > 0);
    std::vector<short> samples(bytes / sizeof(short));
    track.play(true);
    for (int i = 0; i < 2; ++i) {
        alcRenderSamplesSOFT(device, samples.data(), samples.size() / 2);
        REQUIRE(alcGetError(device) == ALC_NO_ERROR);
        // Ignore the small dither OpenAL adds to 16-bit output.
        REQUIRE(std::any_of(samples.begin(), samples.end(), [](int sample) {
            return std::abs(sample) > 128;
        }));
    }
    track.unload();
    REQUIRE_FALSE(track.isLoaded());
    REQUIRE(alGetError() == AL_NO_ERROR);
}

TEST_CASE_METHOD(PlayerFixture, "OpenAL replays music and replaces a loop with a one-shot", "[audio]") {
    using namespace std::chrono_literals;
    player.playMusic(music);
    REQUIRE(player.isMusicPlaying());
    for (int i = 0; i < 8; ++i) {
        player.playMusic(shortClip);
        REQUIRE(player.isMusicPlaying());
        REQUIRE(alGetError() == AL_NO_ERROR);
    }
    player.playMusic(shortClip, false);
    REQUIRE(player.isMusicPlaying());
    const auto deadline = std::chrono::steady_clock::now() + 3s;
    while (player.isMusicPlaying() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(10ms);
    REQUIRE_FALSE(player.isMusicPlaying());
}

TEST_CASE_METHOD(PlayerFixture, "OpenAL keeps music playing after a failed load", "[audio]") {
    player.playMusic(shortClip);
    REQUIRE(player.isMusicPlaying());
    player.playMusic("missing.ogg");
    REQUIRE(player.isMusicPlaying());
    player.setMusicPaused(true);
    REQUIRE_FALSE(player.isMusicPlaying());
    player.setMusicPaused(false);
    REQUIRE(player.isMusicPlaying());
    player.stopMusic();
    player.setMusicPaused(false);
    REQUIRE_FALSE(player.isMusicPlaying());
    REQUIRE(alGetError() == AL_NO_ERROR);
}

TEST_CASE_METHOD(PlayerFixture, "OpenAL releases music before shutdown and can restart", "[audio]") {
    player.playMusic(shortClip);
    REQUIRE(player.isMusicPlaying());
    player.shutdown();
    REQUIRE_FALSE(player.isMusicPlaying());
    REQUIRE(alcGetCurrentContext() == nullptr);
    player.shutdown();
    REQUIRE(player.init());
    player.playMusic(shortClip);
    REQUIRE(player.isMusicPlaying());
    REQUIRE(alGetError() == AL_NO_ERROR);
}
