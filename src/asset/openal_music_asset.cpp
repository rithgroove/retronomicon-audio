#include "retronomicon/asset/openal_music_asset.h"
#include "vorbis_decoder.h"

namespace retronomicon::opengl::asset {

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
        std::vector<char> pcm;
        ALenum format = 0;
        ALsizei frequency = 0;
        if (!decodeVorbis(m_path, pcm, format, frequency))
            return false;

        alGenBuffers(1, &m_buffer);
        alBufferData(m_buffer, format, pcm.data(), static_cast<ALsizei>(pcm.size()), frequency);
        alGenSources(1, &m_source);
        alSourcei(m_source, AL_BUFFER, m_buffer);
        if (alGetError() != AL_NO_ERROR) {
            unload();
            return false;
        }
        m_loaded = true;
        return true;
    }

    /***************************** Unload *****************************/

    void OpenALMusicAsset::unload() {
        if (m_source) {
            alDeleteSources(1, &m_source);
            m_source = 0;
        }
        if (m_buffer) {
            alDeleteBuffers(1, &m_buffer);
            m_buffer = 0;
        }
        m_loaded = false;
        m_playing = false;
    }

    /***************************** Play *****************************/

    void OpenALMusicAsset::play(bool loop) {
        if (!m_source)
            return;

        set_loop(loop);
        alSourcePlay(m_source);
        m_playing = is_playing();
    }

    bool OpenALMusicAsset::is_playing() const noexcept {
        ALint state = AL_STOPPED;
        if (m_source)
            alGetSourcei(m_source, AL_SOURCE_STATE, &state);
        return state == AL_PLAYING;
    }

    void OpenALMusicAsset::set_loop(bool loop) noexcept {
        m_loop = loop;
        if (m_source)
            alSourcei(m_source, AL_LOOPING, loop ? AL_TRUE : AL_FALSE);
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
