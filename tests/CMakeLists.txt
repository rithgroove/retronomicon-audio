add_executable(retronomicon-audio-tests test_sdl_audio_player.cpp)
target_link_libraries(retronomicon-audio-tests PRIVATE
    retronomicon-audio-sdl-mixer Catch2::Catch2WithMain)
target_compile_definitions(retronomicon-audio-tests PRIVATE SDL_MAIN_HANDLED)

include("${RETRO_DIR}/cmake/RetronomiconTests.cmake")
retronomicon_register_tests(retronomicon-audio-tests)
