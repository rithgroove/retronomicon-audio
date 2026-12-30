#pragma once

#include "retronomicon/asset/music_asset.h"
#include <AL/al.h>
#include <string>
#include <array>
#include <memory>

namespace retronomicon::opengl::asset {
    using namespace retronomicon::asset;

    /**
     * @brief Implementation of MusicAsset using OpenAL.
     *
     * Handles loading, playing, stopping, and managing long music tracks.
     * Typically used for background music.
     */
    class OpenALMusicAsset final : public MusicAsset {
    private:
        struct Stream;
        std::unique_ptr<Stream> m_stream;
        std::array<ALuint, 4> m_buffers{};
        bool queueChunk(ALuint buffer);

        /** @brief OpenAL source ID. */
        ALuint m_source{0};

    public:

        /**
         * @brief Construct an OpenALMusicAsset.
         *
         * @param path Path to the audio file.
        */
        OpenALMusicAsset(const std::string& path);

        /**
         * @brief Construct an OpenALMusicAsset.
         * @param path Path to the audio file.
         * @param name Name of the asset.
         */
        OpenALMusicAsset(const std::string& path, const std::string& name);

        /** @brief Destructor — cleans up OpenAL buffers and sources. */
        ~OpenALMusicAsset() override;

        OpenALMusicAsset(const OpenALMusicAsset&) = delete;
        OpenALMusicAsset& operator=(const OpenALMusicAsset&) = delete;

        /** @copydoc MusicAsset::load() */
        bool load() override;

        /** @copydoc MusicAsset::unload() */
        void unload() override;

        /** @copydoc MusicAsset::play() */
        void play(bool loop = true) override;

        /// Refill processed buffers once per frame while playing.
        void update();

        /** @copydoc MusicAsset::stop() */
        void stop() override;

        /** @copydoc MusicAsset::to_string() */
        std::string to_string() const override;

        /***************************** Inline Setters & Getters *****************************/

        /** @brief Returns whether the music is currently playing. */
        bool is_playing() const noexcept;

        /** @brief Returns whether the music is set to loop. */
        inline bool is_looping() const noexcept { return m_loop; }

        /** @brief Sets looping mode. */
        void set_loop(bool loop) noexcept;

        /** @brief Returns the OpenAL source ID. */
        inline ALuint getSource() const noexcept { return m_source; }

        /** @brief Returns the first streaming buffer ID. */
        inline ALuint getBuffer() const noexcept { return m_buffers.front(); }
    };

} // namespace retronomicon::opengl::asset
