#pragma once

#include <AL/al.h>
#include <string>
#include <vector>

namespace retronomicon::opengl::asset {

    bool decodeVorbis(const std::string& path, std::vector<char>& data,
                      ALenum& format, ALsizei& frequency);

} // namespace retronomicon::opengl::asset
