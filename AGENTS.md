# EDUI-Plus Agent Guide

## Start here

Run `git status --short --branch` in this repository before editing. Preserve existing changes and untracked files. This repository is separate from the workspace's other mod projects.

Use the [project map](README.md#project-map) to find local build inputs, the [source guide](src/README.md) to locate runtime and feature code, and the [glossary](CONTEXT.md) for Navigation, market and audio terminology.

Before changing controls, layout, focus, input, or navigation data, read the [native UI guide](docs/native-ui.md#native-controls). Register controls with the game's native components, containers, and events. Let the game manage layout, highlighting, and focus. Preserve existing actions. Keep overlays, ReShade, texture replacement, and simulated input out of the interaction path.

## Build and debug

For builds and tests, follow the [manual build steps](docs/build.md#build-and-checks). After panel or translation edits, rebuild the three panels in all seven languages, test the exported ActionScript, then compile and compare all 21 reconstructions with the generated references. Preserve local originals and tools in `build/`.

For panel 4, keep HOME and PLAYLIST in sync. Test playback, stop, retry cancellation, history and background music with the [audio fixtures](tests/test_radio_audio.cpp) and [player tests](tests/test_radio_player.cpp). Keep disk and media operations on workers. Never wait for workers in `DllMain`.

For installs and rollbacks, follow the [deployment guide](docs/native-ui.md#deployment). EDUI-Plus requires edloader. Preserve the user's plugin order and other mods' settings. Distribute only `build/release/EDUI-Plus.dll`. Keep game assets, exported scripts, generated panels, logs, and personal settings local.

After a game update, or when a control disappears or input fails, use the [troubleshooting guide](docs/native-ui.md#troubleshooting) to find the first failing step. Preserve the version and resource checks so a mismatch leaves the original interface intact.

For releases, use `CMakeLists.txt` as the version source. Check the [release checklist](docs/build.md#before-publishing), both player guides and the example INI. Preserve historical release notes. Keep EDUI-Probe, media, and radio history out of player assets.

Report offline test results, runtime logs, and player-confirmed behavior separately. Do not present a fixture or WARP result as live in-game verification.
