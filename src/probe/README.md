# EDUI-Probe

EDUI-Probe is an optional Windows x64 developer tool for observing Elite Dangerous Odyssey's native UI. Players only need EDUI-Plus and [edloader](https://github.com/arturbac/edloader). The player installation and release package omit the probe.

## Build and check

Run from the repository root with Visual Studio 2022 C++ Build Tools, Windows SDK and CMake 3.25 or newer. The standalone build needs no game panel exports.

```powershell
cmake -S . -B build/probe -G "Visual Studio 17 2022" -A x64 -DEDUI_PROBE_ONLY=ON
cmake --build build/probe --config Release --target EDUI-Probe
```

The output is `build/probe/devtools/EDUI-Probe.dll`. To exercise both modes, follow the [full player build](../../docs/build.md#build-and-checks) through staging the player DLL, then run these commands with `$loaderDll` pointing to edloader's own DLL.

```powershell
cmake --build --preset windows-release --target test_probe_bridge
py -3.13 -B tests/test_probe.py $loaderDll --bridge build/windows-release/devtools/test_probe_bridge.exe
```

The second build writes the probe and fixture under `build/windows-release/devtools/`. The tests use temporary edloader roots, Windows WARP and synthetic metadata. They check device forwarding, rejection of an unsupported host, conflicting configurations, protocol checks, filtering and sampling. Live UI behavior still requires an in-game test.

## Choose a mode

Close the game. Copy `EDUI-Probe.dll` to `%USERPROFILE%\edloader\plugins\` and edit `%USERPROFILE%\edloader\edloader.txt`. Keep the original DLL filenames and preserve other plugins in their existing order.

**Standalone** — Temporarily comment out EDUI-Plus. Add the following line. The probe observes the reviewed UI interfaces, forwards the original calls and leaves the panels unchanged. It does not enable search, keyboard capture or custom audio.

```text
EDUI-Probe.dll
```

Standalone uses the same automatic Odyssey 4.5 compatibility checks as EDUI-Plus. No INI is required. An unsupported host produces a status record and no UI observations.

**Subscriber** — Use the matching EDUI-Plus build. Add the prefixed line immediately before the existing EDUI-Plus line.

```text
+EDUI-Probe.dll
EDUI-Plus.dll
```

You can keep this setup for everyday play. Use the same EDUI-Plus DLL you distribute to players. The `+` tells edloader to load the observer outside the device chain. EDUI-Plus checks compatibility, owns the UI interfaces and sends only validated metadata, including the selected locale and successful panel replacements. Listing both DLLs as ordinary chain entries disables observation. A passive probe alone receives no observations.

After startup, check `logs/EDUI-Plus.log` for `probe: optional observer connected` and the latest Probe session for `subscriber` and `ready`. The selected language is recorded when the first supported panel is processed. A session that ends at the main menu may have no language or replacement records.

To stop observing, remove the probe line, restore any previously commented player line and restart the game.

## Read the output

The default file is `%USERPROFILE%\edloader\logs\EDUI-Probe.jsonl`. A custom edloader root determines the actual config and log directories. Group JSON lines by `session` to separate launches. Visit Navigation and SET FILTERS, then the station market and panel 4 → PLAYLIST. In subscriber mode check for `replaced` entries for `CockpitExternalPanel:gfx`, `TradeCargoMenu2:gfx` and `CockpitInternalPanel2:gfx`. HOME and PLAYLIST share that last resource. Opening a tab can reuse an already loaded panel.

The Probe observes UI resources. Use `logs/EDUI-Plus.log` and a listening test to verify playback, background music and stopping on exit. Keep media paths, personal settings and playback history out of bug reports.

- `session` records the active mode. `status` reports whether the common UI interfaces were ready.
- `panel` records a short resource identifier ending in `:gfx`, the observation stage, format, size and first available SHA-256 for each name, stage, format and size. Empty hashes and zero bytes mean that only the name was observed. The digest is sampled once per group, so same-size changes during one session can go undetected.
- `event` records a fixed list of panel, filter, location and map action names. The observer excludes text entry, arguments, key presses, commander details and panel contents.
- Counts are cumulative samples. The background writer can combine updates. Each session tracks up to 256 distinct groups, with 32 reserved for cockpit and market panels, actions and status.

Only requests passing through the reviewed interfaces are visible. Another mod may supply a UI resource through a different path. A lookup or replacement record alone cannot prove that a button was visible or usable.

From the repository root, run `py -3.13 -B tools/compare_ui_sessions.py` to summarize the current session or compare the most recent two. You may pass a different local JSONL file as the last argument. Visit the same screens in both runs. The report separates changed original panel hashes, incomplete evidence and screens seen in only one session. It excludes known replacement hashes from the comparison. Run `py -3.13 -B tests/test_ui_sessions.py` to verify the comparison on synthetic logs.
