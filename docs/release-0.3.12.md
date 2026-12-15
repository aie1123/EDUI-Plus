# EDUI-Plus 0.3.12 pre-release notes

**Status: local release candidate. Odyssey 4.5.0.1 (r337574/r0) passed in-game validation. This pre-release has not been published.**

This build adds a reviewed executable profile for Elite Dangerous Odyssey 4.5.0.1 (r337574/r0), alongside the previously supported Odyssey 4.5.0.0 (r337337/r0).

## Verified

- Exact executable SHA-256 and size for each supported build
- A unique resource lookup signature at each profile's reviewed RVA
- A unique communication dispatcher signature at each reviewed RVA
- `GetGenericParam`, `SendEventToGame`, and `GetMappedFontName` bindings remain 27, 4, and 28 in 4.5.0.1
- Navigation event and destination data checks passed on 4.5.0.1
- The dispatcher's GetGenericParam result path matches the verified number return used by the keyboard bridge
- The existing panel delta still reconstructs the local 4.5.0.0 CFX reference byte for byte
- In-game validation on Odyssey 4.5.0.1 confirmed the plugin loaded, replaced the Navigation panel, and accepted keyboard text for filtering
- Runtime logs recorded a nonempty native search field after filtering, and the live feature worked normally

## In-game validation

The live log identified Odyssey 4.5.0.1 (r337574/r0), installed the resource hook, and recorded `replaced CockpitExternalPanel:gfx with native SEARCH panel CFX`. It also recorded keyboard capture, a foreground character, and nonempty text after filtering. The test ran with the existing edworld and ReShade chain. VR remains untested.

## Requirements

- Windows x64
- Elite Dangerous Odyssey 4.5.0.0 (r337337/r0) or 4.5.0.1 (r337574/r0)
- edloader, isolated WARP checks run with v1.4.0
- Flat-screen mode. VR is untested.

ED-UP, edworld, EDBF, and ReShade are optional.

## Build and local artifact

Run the manual steps in the [developer guide](../README.md#build-and-checks). For a player test, attach only `EDUI-Plus.dll`. Do not distribute the local CFX files or extracted game resources.

- File `build/release/EDUI-Plus.dll`
- Size `348,160` bytes
- SHA-256 `0ceff81639083e23b32a2efaedf2d5cb55d9fbb80a37698f08f3b6deef1dc733`

The local build is ready for release review. Before publication, verify the repository license and game-content distribution terms. Attach only the DLL listed above.
