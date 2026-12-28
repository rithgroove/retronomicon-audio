cmake_minimum_required(VERSION 3.15)
project(retronomicon-audio VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT TARGET retronomicon)
    message(FATAL_ERROR "retronomicon-audio must be built from the workspace after retronomicon")
endif()

if(RETRONOMICON_AUDIO_BACKEND STREQUAL "SDL_MIXER")
    # SDL and Vulkan graphics already provide SDL2 in this build.
    if(NOT TARGET SDL2::SDL2)
        add_subdirectory(external/SDL2 EXCLUDE_FROM_ALL)
    endif()

    foreach(codec IN ITEMS OPUS WAVPACK FLAC MIDI MOD MP3)
        set(SDL2MIXER_${codec} OFF CACHE BOOL "" FORCE)
    endforeach()
    set(SDL2MIXER_VORBIS STB CACHE STRING "" FORCE)
    add_subdirectory(external/SDL2_mixer EXCLUDE_FROM_ALL)

    add_library(retronomicon-audio-sdl-mixer
        src/audio/sdl_audio_player.cpp
        src/asset/sdl_music_asset.cpp
        src/asset/sdl_sound_effect_asset.cpp
    )
    target_include_directories(retronomicon-audio-sdl-mixer PUBLIC include)
    target_link_libraries(retronomicon-audio-sdl-mixer PUBLIC retronomicon SDL2::SDL2 SDL2_mixer)
    target_compile_definitions(retronomicon-audio-sdl-mixer PUBLIC RETRONOMICON_AUDIO_BACKEND_SDL_MIXER=1)
    add_subdirectory(tests)
elseif(RETRONOMICON_AUDIO_BACKEND STREQUAL "OPENAL")
    add_subdirectory(external/openal EXCLUDE_FROM_ALL)

    add_library(retronomicon-audio-openal
        src/audio/openal_audio_player.cpp
        src/asset/openal_music_asset.cpp
        src/asset/vorbis_decoder.cpp
        src/asset/openal_sound_effect_asset.cpp
    )
    target_include_directories(retronomicon-audio-openal PUBLIC include PRIVATE ${RETRO_DIR}/external/stb)
    target_link_libraries(retronomicon-audio-openal PUBLIC retronomicon OpenAL)
    target_compile_definitions(retronomicon-audio-openal PUBLIC RETRONOMICON_AUDIO_BACKEND_OPENAL=1)
    add_subdirectory(tests)
elseif(RETRONOMICON_AUDIO_BACKEND STREQUAL "XAUDIO2")
    add_library(retronomicon-audio-xaudio2 INTERFACE)
    target_link_libraries(retronomicon-audio-xaudio2 INTERFACE retronomicon)
    target_compile_definitions(retronomicon-audio-xaudio2 INTERFACE RETRONOMICON_AUDIO_BACKEND_XAUDIO2=1)
endif()
