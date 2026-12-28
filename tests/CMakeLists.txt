if(RETRONOMICON_AUDIO_BACKEND STREQUAL "SDL_MIXER")
    add_executable(retronomicon-audio-tests test_sdl_audio_player.cpp)
    target_link_libraries(retronomicon-audio-tests PRIVATE retronomicon-audio-sdl-mixer)
    target_compile_definitions(retronomicon-audio-tests PRIVATE SDL_MAIN_HANDLED)
else()
    add_executable(retronomicon-audio-tests test_openal_audio_player.cpp)
    target_link_libraries(retronomicon-audio-tests PRIVATE retronomicon-audio-openal)
    target_compile_definitions(retronomicon-audio-tests PRIVATE
        AL_ALEXT_PROTOTYPES TEST_SOUND_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../asset/sound/")
endif()

target_link_libraries(retronomicon-audio-tests PRIVATE Catch2::Catch2WithMain)
include("${RETRO_DIR}/cmake/RetronomiconTests.cmake")
retronomicon_register_tests(retronomicon-audio-tests)
