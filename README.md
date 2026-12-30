# retronomicon-audio

Audio backend boundary for Retronomicon.

This module owns audio backend targets independently from graphics backends:

- `retronomicon-audio-sdl-mixer`
- `retronomicon-audio-openal`
- `retronomicon-audio-xaudio2`

`SDL_MIXER` and `OPENAL` now build as explicit audio targets selected from the
workspace root. `XAUDIO2` remains a compile-definition scaffold until a concrete
Windows implementation exists.

## Dependencies

Players and asset implementations live in `src/audio/` and `src/asset/`.
The public headers retain their paths under `retronomicon/audio/` and
`retronomicon/asset/`. Link the selected audio target to inherit its includes.

Initialize the workspace with `git submodule update --init --recursive`.
The audio module pins SDL2, SDL2_mixer and OpenAL Soft under `external/`.
SDL_mixer uses the existing SDL2 target for SDL or Vulkan graphics and
builds the local copy otherwise. OpenAL Soft requires a C++20 compiler.
The engine and audio players use C++17.

## Build Examples

Run from the workspace root. These configurations use no graphics driver.
Add `-DRETRONOMICON_GRAPHICS_BACKEND=SDL` or `OPENGL` to include one.

```sh
cmake -S . -B build-mixer -DRETRONOMICON_AUDIO_BACKEND=SDL_MIXER
cmake --build build-mixer --target retronomicon-audio-sdl-mixer

cmake -S . -B build-openal -DRETRONOMICON_AUDIO_BACKEND=OPENAL
cmake --build build-openal --target retronomicon-audio-openal
```

## Playback tests

Build `retronomicon-audio-tests` for the selected backend. The suite runs
after linking. SDL uses the dummy driver. OpenAL Soft uses its null driver
and renders a short clip into memory to verify that repeated loops produce
non-silent samples. The OpenAL tests use the workspace's `asset/sound/` files.

## OpenAL music

OpenAL streams mono or stereo Ogg Vorbis through four 4,096-frame buffers.
At 48 kHz this queues about 341 ms of audio, at most 64 KiB of stereo
16-bit PCM per track, plus decoder state and a 16 KiB scratch buffer.
Sound effects remain fully decoded and cached.

Call `update()` every frame on the thread with the active OpenAL context.
If a long frame empties the queue, the next update refills it and resumes
playback. Keep updating during a fade-out.

```cpp
// With an initialized IAudioPlayer& player, start once.
player.playMusic("asset/sound/music/background_music.ogg", true, 500);

// Each frame, including while fading out.
player.update();

// When leaving the scene, request a 250 ms fade once.
player.stopMusic(250);
```

Fades scale the current master and music volumes. Pausing freezes a fade.
Stopping a paused track releases it immediately. A failed replacement
leaves the previous track playing. Direct users of `OpenALMusicAsset`
must call its `update()` each frame too.

## New Backend Rule

New audio backends should expose one target named
`retronomicon-audio-<backend>` and implement `retronomicon::audio::IAudioPlayer`.
Keep backend-specific dependency headers out of `retronomicon/include` so the
core remains portable.
