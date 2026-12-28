# Repository Guidelines

## Project Structure

`retronomicon-audio` defines the RetroNomicon audio backend targets, independent of the graphics backends. See [README.md](README.md) for the targets, where their sources currently live and the migration checklist.

Players live in `src/audio/`, assets in `src/asset/` and public headers in `include/retronomicon/`. Keep the existing SDL and OpenGL namespaces for callers. Treat `external/` as pinned dependencies.

## Build

Build from the workspace after the `retronomicon` target exists. Select `SDL_MIXER` or `OPENAL` independently of graphics. Reuse an existing `SDL2::SDL2` target. The audio module supplies its own SDL2 checkout when necessary. See the README for verification commands.

## Adding Backends

Expose one target named `retronomicon-audio-<backend>` that implements `retronomicon::audio::IAudioPlayer`. Keep public headers under `include/retronomicon/audio/` and keep backend dependency headers out of the engine's `include/`. Add a fake audio player test in the engine before changing the `IAudioPlayer` contract.

## Commits

Use short, lowercase, imperative commit subjects such as `build concrete audio backend targets`. Update the README when a backend's source location or requirements change. Publish commits before updating a parent workspace's pointer to this repository.
