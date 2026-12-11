# Repository Guidelines

## Project Structure

`retronomicon-audio` defines the RetroNomicon audio backend targets, independent of the graphics backends. See [README.md](README.md) for the targets, where their sources currently live and the migration checklist.

- `retronomicon-audio-sdl-mixer` compiles the SDL_mixer player from the SDL graphics backend.
- `retronomicon-audio-openal` compiles the OpenAL player from the OpenGL graphics backend.
- `retronomicon-audio-xaudio2` is a compile-definition scaffold with no implementation.

Each target falls back to an interface target that carries only its `RETRONOMICON_AUDIO_BACKEND_<NAME>` definition when its dependencies are missing.

## Build

`CMakeLists.txt` must be added from a workspace after the `retronomicon` target exists. It resolves sources from `RETRONOMICON_WORKSPACE_DIR` as `retronomicon/`, `retronomicon-sdl/` and `retronomicon-opengl/`. The SDL_mixer backend requires `RETRONOMICON_GRAPHICS_BACKEND=SDL` and the OpenAL backend requires `RETRONOMICON_GRAPHICS_BACKEND=OPENGL` until this repository vendors its own dependencies. Build the affected target with the README examples.

## Adding Backends

Expose one target named `retronomicon-audio-<backend>` that implements `retronomicon::audio::IAudioPlayer`. Keep public headers under `include/retronomicon/audio/` and keep backend dependency headers out of the engine's `include/`. Add a fake audio player test in the engine before changing the `IAudioPlayer` contract.

## Commits

Use short, lowercase, imperative commit subjects such as `build concrete audio backend targets`. Update the README when a backend's source location or requirements change. Publish commits before updating a parent workspace's pointer to this repository.
