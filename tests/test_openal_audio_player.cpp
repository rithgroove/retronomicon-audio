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

    void initLoopback() {
        REQUIRE(device);
        const ALCint attributes[] = {
            ALC_FREQUENCY, 24000, ALC_FORMAT_CHANNELS_SOFT, ALC_STEREO_SOFT,
            ALC_FORMAT_TYPE_SOFT, ALC_SHORT_SOFT, 0
        };
        context = alcCreateContext(device, attributes);
        REQUIRE(context);
        REQUIRE(alcMakeContextCurrent(context));
    }

    ~LoopbackFixture() {
        alcMakeContextCurrent(nullptr);
        if (context) alcDestroyContext(context);
        if (device) alcCloseDevice(device);
    }
};

} // namespace

TEST_CASE_METHOD(LoopbackFixture, "OpenAL renders non-silent Ogg samples on successive loops", "[audio]") {
    initLoopback();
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
    while (player.isMusicPlaying() && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(10ms);
        player.update();
    }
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

TEST_CASE_METHOD(LoopbackFixture, "OpenAL refills a bounded queue and recovers after starvation", "[audio]") {
    initLoopback();
    retronomicon::opengl::asset::OpenALMusicAsset track(music);
    REQUIRE(track.load());
    track.play(false);
    ALint queued = 0, bytes = 0;
    alGetSourcei(track.getSource(), AL_BUFFERS_QUEUED, &queued);
    alGetBufferi(track.getBuffer(), AL_SIZE, &bytes);
    REQUIRE(queued == 4);
    REQUIRE(bytes <= 4096 * 2 * sizeof(short));

    std::vector<short> output(24000 * 2);
    alcRenderSamplesSOFT(device, output.data(), 24000);
    REQUIRE_FALSE(track.is_playing());
    track.update();
    REQUIRE(track.is_playing());
    alGetSourcei(track.getSource(), AL_BUFFERS_QUEUED, &queued);
    REQUIRE(queued == 4);
    track.stop();
    track.update();
    REQUIRE_FALSE(track.is_playing());
    track.play(false);
    REQUIRE(track.is_playing());
    REQUIRE(alGetError() == AL_NO_ERROR);
}

TEST_CASE_METHOD(LoopbackFixture, "OpenAL drains one-shots and keeps short loops playing", "[audio]") {
    initLoopback();
    retronomicon::opengl::asset::OpenALMusicAsset track(shortClip);
    REQUIRE(track.load());
    std::vector<short> output(480 * 2);
    for (bool loop : {false, true}) {
        track.play(loop);
        for (int i = 0; i < 150; ++i) {
            alcRenderSamplesSOFT(device, output.data(), 480);
            track.update();
        }
        REQUIRE(track.is_playing() == loop);
        REQUIRE(track.isPlaying() == loop);
        REQUIRE(alGetError() == AL_NO_ERROR);
    }
}

TEST_CASE_METHOD(PlayerFixture, "OpenAL pauses fades and scales them with music and master volume", "[audio]") {
    using namespace std::chrono_literals;
    player.playMusic(music, true, 500);
    REQUIRE(player.getMusicGain() == 0.0f);
    std::this_thread::sleep_for(20ms);
    player.setMusicPaused(true);
    const float gain = player.getMusicGain();
    REQUIRE(gain > 0.0f);
    REQUIRE(gain < 1.0f);
    player.setMasterVolume(0.5f);
    player.setMusicVolume(0.5f);
    std::this_thread::sleep_for(30ms);
    player.update();
    REQUIRE(player.getMusicGain() == gain * 0.25f);
    player.setMusicPaused(false);
    player.stopMusic(100);
    std::this_thread::sleep_for(20ms);
    player.update();
    REQUIRE(player.getMusicGain() < gain * 0.25f);
    REQUIRE(player.getMusicGain() > 0.0f);
    std::this_thread::sleep_for(100ms);
    player.update();
    REQUIRE_FALSE(player.isMusicPlaying());
    player.playMusic(music, true, 10);
    std::this_thread::sleep_for(20ms);
    player.update();
    REQUIRE(player.getMusicGain() == 0.25f);
    REQUIRE(alGetError() == AL_NO_ERROR);
}
