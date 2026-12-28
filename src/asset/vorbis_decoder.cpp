#include "vorbis_decoder.h"

#include <cstdlib>
#include <limits>
#include <memory>

// Compile the implementation once for both music and sound effects.
#include "stb_vorbis.c"

namespace retronomicon::opengl::asset {

    bool decodeVorbis(const std::string& path, std::vector<char>& data,
                      ALenum& format, ALsizei& frequency) {
        int channels = 0, sampleRate = 0;
        short* output = nullptr;
        const int frames = stb_vorbis_decode_filename(path.c_str(), &channels, &sampleRate, &output);
        std::unique_ptr<short, decltype(&std::free)> samples(output, std::free);
        if (frames <= 0 || sampleRate <= 0 || (channels != 1 && channels != 2))
            return false;

        const auto frameBytes = channels * sizeof(short);
        if (static_cast<std::size_t>(frames) > std::numeric_limits<ALsizei>::max() / frameBytes)
            return false;

        const auto* bytes = reinterpret_cast<const char*>(samples.get());
        data.assign(bytes, bytes + frames * frameBytes);
        format = channels == 1 ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;
        frequency = sampleRate;
        return true;
    }

} // namespace retronomicon::opengl::asset
