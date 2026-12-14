# EDUI-Plus Agent Guide

## Start here

Run `git status --short --branch` in this repository before editing. Preserve existing changes and untracked files. This repository is separate from the workspace's other mod projects.

Use the [project map](README.md#project-map) to find local build inputs, the [source guide](src/README.md) to locate runtime and feature code, and the [glossary](CONTEXT.md) for Navigation terminology.

Before changing controls, layout, focus, input, or navigation data, read the [native UI guide](docs/native-ui.md#native-controls). Register controls with the game's native components, containers, and events. Let the game manage layout, highlighting, and focus. Preserve existing actions. Keep overlays, ReShade, texture replacement, and simulated input out of the interaction path.

## Build and debug

For builds and tests, follow the [manual build steps](README.md#build-and-checks). Generate the delta from the reviewed local panel, test the exported ActionScript, then compile and verify reconstruction against the reference CFX. Preserve local originals and tools in `build/`.

For installs and rollbacks, follow the [deployment guide](docs/native-ui.md#deployment). EDUI-Plus requires edloader. Preserve the user's plugin order and other mods' settings. Distribute only `build/release/EDUI-Plus.dll`. Keep game assets, exported scripts, generated panels, logs, and personal settings local.

After a game update, or when a control disappears or input fails, use the [troubleshooting guide](docs/native-ui.md#troubleshooting) to find the first failing step. Preserve the version and resource checks so a mismatch leaves the original interface intact.

Report offline test results, runtime logs, and player-confirmed behavior separately. Do not present a fixture or WARP result as live in-game verification.
