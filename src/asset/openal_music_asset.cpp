#include "retronomicon/asset/openal_music_asset.h"
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
#include <limits>

namespace retronomicon::opengl::asset {

    struct OpenALMusicAsset::Stream {
        std::unique_ptr<stb_vorbis, decltype(&stb_vorbis_close)> decoder{nullptr, stb_vorbis_close};
        stb_vorbis_info info{};
        static constexpr int frames = 4096;
        std::array<short, frames * 2> samples;
        bool started = false;
    };

    /***************************** Constructor *****************************/

    OpenALMusicAsset::OpenALMusicAsset(const std::string& path)
        : OpenALMusicAsset(path, std::filesystem::path(path).filename().string())
    {
        // delegates to the two-parameter constructor
    }

    OpenALMusicAsset::OpenALMusicAsset(const std::string& path, const std::string& name)
        : MusicAsset(path, name) {
    }

    /***************************** Destructor *****************************/

    OpenALMusicAsset::~OpenALMusicAsset() {
        unload();
    }

    /***************************** Load *****************************/

    bool OpenALMusicAsset::load() {
        unload();
        auto stream = std::make_unique<Stream>();
        stream->decoder.reset(stb_vorbis_open_filename(m_path.c_str(), nullptr, nullptr));
        if (!stream->decoder) return false;
        stream->info = stb_vorbis_get_info(stream->decoder.get());
        const auto& info = stream->info;
        if ((info.channels != 1 && info.channels != 2) || !info.sample_rate ||
            info.sample_rate > std::numeric_limits<ALsizei>::max()) return false;

        m_stream = std::move(stream);
        alGenBuffers(m_buffers.size(), m_buffers.data());
        alGenSources(1, &m_source);
        // Validate the first chunk before replacing a working track.
        m_loop = false;
        if (alGetError() != AL_NO_ERROR || !queueChunk(m_buffers.front())) {
            unload();
            return false;
        }
        m_loaded = true;
        return true;
    }

    bool OpenALMusicAsset::queueChunk(ALuint buffer) {
        auto& stream = *m_stream;
        auto* decoder = stream.decoder.get();
        const int channels = stream.info.channels;
        int frames = 0;
        bool rewound = false;
        while (frames < Stream::frames) {
            const int count = stb_vorbis_get_samples_short_interleaved(
                decoder, channels, stream.samples.data() + frames * channels,
                (Stream::frames - frames) * channels);
            if (count > 0) {
                frames += count;
                rewound = false;
            } else {
                // A second empty read after seeking means there's nothing to loop.
                if (!m_loop || rewound || !stb_vorbis_seek_start(decoder)) break;
                rewound = true;
            }
        }
        if (!frames) return false;
        alBufferData(buffer, channels == 1 ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16,
                     stream.samples.data(), frames * channels * sizeof(short), stream.info.sample_rate);
        alSourceQueueBuffers(m_source, 1, &buffer);
        return alGetError() == AL_NO_ERROR;
    }

    /***************************** Unload *****************************/

    void OpenALMusicAsset::unload() {
        if (m_source) {
            alDeleteSources(1, &m_source);
            m_source = 0;
        }
        if (m_buffers.front()) {
            alDeleteBuffers(m_buffers.size(), m_buffers.data());
            m_buffers.fill(0);
        }
        m_stream.reset();
        m_loaded = false;
        m_playing = false;
    }

    /***************************** Play *****************************/

    void OpenALMusicAsset::play(bool loop) {
        if (!m_loaded) return;
        set_loop(loop);
        std::size_t first = 1;
        if (m_stream->started) {
            stop();
            alSourcei(m_source, AL_BUFFER, 0);
            if (!stb_vorbis_seek_start(m_stream->decoder.get())) return;
            first = 0;
        }
        m_stream->started = true;
        for (auto i = first; i < m_buffers.size(); ++i) {
            if (!queueChunk(m_buffers[i])) break;
        }
        alSourcePlay(m_source);
        m_playing = is_playing();
    }

    void OpenALMusicAsset::update() {
        if (!m_playing) return;
        // Snapshot state first. If the device drains during refill, recover on
        // the next tick after unqueuing all the newly processed buffers.
        ALint state = 0;
        alGetSourcei(m_source, AL_SOURCE_STATE, &state);
        ALint processed = 0;
        alGetSourcei(m_source, AL_BUFFERS_PROCESSED, &processed);
        while (processed-- > 0) {
            ALuint buffer = 0;
            alSourceUnqueueBuffers(m_source, 1, &buffer);
            if (buffer) queueChunk(buffer);
        }
        ALint queued = 0;
        alGetSourcei(m_source, AL_BUFFERS_QUEUED, &queued);
        if (!queued) m_playing = false;
        else if (state == AL_STOPPED) alSourcePlay(m_source); // Recover from starvation.
    }

    bool OpenALMusicAsset::is_playing() const noexcept {
        ALint state = AL_STOPPED;
        if (m_source)
            alGetSourcei(m_source, AL_SOURCE_STATE, &state);
        return state == AL_PLAYING;
    }

    void OpenALMusicAsset::set_loop(bool loop) noexcept {
        m_loop = loop;
    }

    /***************************** Stop *****************************/

    void OpenALMusicAsset::stop() {
        if (m_source)
            alSourceStop(m_source);
        m_playing = false;
    }

    /***************************** To String *****************************/

    std::string OpenALMusicAsset::to_string() const {
        return "[OpenALMusicAsset]\n-name=" + m_name +
               "\n-path=" + m_path +
               "\n-playing=" + (is_playing() ? "true" : "false") +
               "\n-loop=" + (m_loop ? "true" : "false") + "\n";
    }

} // namespace retronomicon::opengl::asset
