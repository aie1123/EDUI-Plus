# EDUI-Plus 0.3.11 pre-release notes

**Status: local test package. Do not publish this pre-release yet.**

This build changes the project and runtime package name to `EDUI-Plus` and reduces the player download to one file, `EDUI-Plus.dll`. The DLL reconstructs the patched Navigation panel from the matching original panel already loaded in memory. It does not install or change a game resource file.

The existing Navigation SEARCH interaction carries over. It adds a native Search button below SET FILTERS, filters the current destinations as you type, and retains category filters and the DISTANCE label.

## Requirements

- Windows x64
- Elite Dangerous Odyssey 4.5.0.0 (r337337/r0), exact executable and original panel required
- edloader, isolated WARP loading checked with v1.4.0
- Odyssey in-game validation of the new single-DLL resource reconstruction is still pending

ED-UP, edworld, EDBF and ReShade are optional. VR remains untested.

## Checks so far

- Release build and version metadata
- Exact decompressed byte comparison between the in-memory reconstruction and local FFDec export
- Resource bounds, hash, truncated-source and mismatch tests
- Edloader isolated WARP enabled, disabled, and missing-loader fallback
- One-DLL install staging, third-party notices, no complete CFX payload
- Native search input and filtering fixture

These checks do not establish successful rendering and input in a live game session. Please test in-game before making a public pre-release.

## Player download

If a compatible pre-release is published, attach only `EDUI-Plus.dll`. The game build, edloader requirement, install sequence, keyboard and controller checks, and issue-report fields are in [the player guide](../README.md#install-the-test-build).

## Local artifact

- File `build/release/EDUI-Plus.dll`
- Size `346,624` bytes
- SHA-256 `5c65900ec396f3c48e4dc4c11080e85ab8850a856db0298f1bf1e652879da2df`

Before publishing, rerun the documented resource build and release checks, confirm the matching game version, complete an in-game test, and settle the repository license and game-content distribution terms.
