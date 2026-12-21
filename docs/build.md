# Building and testing EDUI-Plus

[Player installation](../README.md#installation) · [Source layout](../src/README.md) · [Native controls](#native-controls) · [Optional Probe](../src/probe/README.md)

## Build and checks

These steps are for developers. The Windows x64 build uses Visual Studio 2022 with Desktop development with C++, Windows SDK, CMake 3.25+, Python 3.13, zopfli 0.4.3, Node.js, Java and FFDec 26.6.0 with playerglobal.

Place FFDec at `build/ffdec/ffdec-cli.jar` and use three reviewed CFX files from your own matching game installation. The repository omits game resources and their extraction step.

| Resource | Default local input |
| --- | --- |
| Navigation · `CockpitExternalPanel:gfx` v12 | `build/stock.cfx` |
| Market · `TradeCargoMenu2:gfx` from Odyssey 4.5.0.1 | `build/references/TradeCargoMenu2_stock.cfx` |
| Panel 4 · `CockpitInternalPanel2:gfx` v22 | `build/references/radio-stock/stock.cfx` |

Run in PowerShell from this repository. Set `$gameDir` to the directory containing `EliteDangerous64.exe` and `$loaderDll` to the actual edloader DLL you installed. The example uses edloader's default name. If another mod owns that filename, supply the path to edloader's own DLL.

```powershell
$gameDir = 'D:\SteamLibrary\steamapps\common\Elite Dangerous\Products\elite-dangerous-odyssey-64'
$marketStock = 'build\references\TradeCargoMenu2_stock.cfx'
$radioStock = 'build\references\radio-stock\stock.cfx'
$loaderDll = Join-Path $gameDir 'd3d11.dll'
py -3.13 -m pip install --target build/ui-check-deps zopfli==0.4.3
py -3.13 -B tools/localization.py
py -3.13 -B tools/radio_text.py
py -3.13 -B tests/test_localization.py
py -3.13 -B tests/test_radio_text.py
py -3.13 -B tests/test_radio_resource.py
py -3.13 -B tools/build_localized_panels.py --market-stock $marketStock --radio-stock $radioStock
py -3.13 -B tests/test_panel_locales.py
foreach ($lang in 'en-GB','fr-FR','de-DE','ru-RU','es-ES','pt-BR','zh-CN') {
    $base = 'build\native-package'
    if ($lang -ne 'en-GB') { $base = Join-Path $base $lang }
    node tests/test_search.mjs "$base\verified.as"
    node tests/test_market.mjs "$base\verified_market_list.as"
    node tests/test_quantity.mjs "$base\verified_market_content.as"
    node tests/test_radio_home.mjs "build\native-package\locales\$lang\radio\verified_home.as"
    node tests/test_radio_playlist.mjs "build\native-package\locales\$lang\radio\verified_playlist.as"
}
cmake --preset windows-release
cmake --build --preset windows-release --target EDUI-Plus test_resource test_localized_panels test_radio_audio test_radio_catalog test_radio_player test_radio_history test_radio_travel
& '.\build\windows-release\Release\test_radio_history.exe'
& '.\build\windows-release\Release\test_radio_audio.exe'
& '.\build\windows-release\Release\test_radio_catalog.exe'
& '.\build\windows-release\Release\test_radio_player.exe'
& '.\build\windows-release\Release\test_radio_travel.exe'
& '.\build\windows-release\Release\test_localized_panels.exe' build\stock.cfx $marketStock build\native-package $radioStock
& '.\build\windows-release\Release\test_resource.exe' --check-compatibility "$gameDir\EliteDangerous64.exe"
& '.\build\windows-release\Release\test_resource.exe' "$gameDir\EliteDangerous64.exe" build\stock.cfx 'build\native-package\EDUI-Plus_cockpit.cfx' $marketStock 'build\native-package\EDUI-Plus_market.cfx' $radioStock 'build\native-package\locales\en-GB\radio\_radio.cfx'
cmake --install build/windows-release --config Release --prefix build/release
py -3.13 -B tests/test_release.py --market-stock $marketStock --radio-stock $radioStock
py -3.13 -B tests/test_loader.py $loaderDll
py -3.13 -B tests/test_loader.py $loaderDll --disabled
py -3.13 -B tests/test_loader.py $loaderDll --compatible
py -3.13 -B tests/test_loader.py $loaderDll --old-ini
py -3.13 -B tests/test_loader.py $loaderDll --without-loader
```

Check the exit status of each command before staging or publishing. The audio tests use silent WAV and MP3 fixtures and require Windows Media Foundation with a working playback device. They do not contact live stations. `test_radio_travel` uses simulated streams and a temporary Journal to verify disconnects, reconnections and cancellation.

Regenerate all 21 deltas after editing panels or translations. `build_localized_panels.py` calls `build_radio_resource.py --all` automatically. The builder verifies each original hash, imports the modified classes, preserves the trailer and checks translated labels on readback. Only deltas go into the DLL. The final two `test_resource.exe` arguments enable the additional panel 4 comparison.

The optional `--check-compatibility` diagnostic deliberately hides every profile to exercise the 4.5.0.2 interface checks. Historical profiles provide regression fixtures and a fast path for exact matches. CMake verifies SHA-256 for libdeflate and yyjson. Offline builds can cache their archives at `build/libdeflate-v1.24.tar.gz` and `build/yyjson-0.12.0.tar.gz`.

The resource test checks the reviewed executable, keyboard routing and a byte-for-byte comparison between the reconstructed and reference panels after decompression. The release test checks the staged file and notices. WARP runs in separate processes and tests loading, disabling and the missing-loader fallback. These checks leave game timing, input focus and layout for [in-game testing](#native-controls).

For a release, attach only **`build/release/EDUI-Plus.dll`**. Include its SHA-256 and the tested game and edloader versions in the release notes. Keep `build/native-package/` and all game files local.

### Before publishing

- Set the version in `CMakeLists.txt`. It supplies the log banner and Windows version resources. Check both the staged DLL version and SHA-256 after the final build.
- Update both READMEs, localized screenshots or captions as needed, the issue form and release notes. Use the same player DLL for the loader checks and the release asset.
- Run [the optional Probe checks](../src/probe/README.md#build-and-check) after changes to the shared dispatcher or panel lookup. Keep developer DLLs out of the release directory.
- Keep the original panels, FFDec exports, generated headers, INI files, playback history and local captures out of Git. Verify the uploaded asset against the staged file.

## Native controls

The in-game search controls use Elite's native Scaleform components. Navigation adds SEARCH below SET FILTERS and its optional clear button. The station market adds SEARCH below FILTERS and keeps the BUY/SELL toggles and filter dialog intact. The game owns layout, highlighting, focus traversal and activation. Leave each panel untouched when its resource check fails. No overlay, texture patch, simulated input or replacement of an existing filter action is used.

Acceptance requires the following checks in the game.

1. SEARCH appears once beneath SET FILTERS, including after switching tabs or reopening the panel. Its label sits above its icon.
2. Keyboard and controller navigation traverse SET FILTERS, SEARCH and GALAXY MAP in both directions. Each control retains its own action.
3. Back from search restores focus to SEARCH. The original filter dialog and other tabs work independently.
4. The game keeps controls aligned across FOV, resolution and aspect ratio changes.
5. In the station market, a query filters the active BUY or SELL list and result selection keeps the original commodity ID and market action.
6. Switch between GalNet, a live station and a local track on panel 4. Check focus, volume, playback controls and titles on both PLAYLIST and HOME. Verify that only one source plays at a time.
7. Play a local track. Check restart, the resume toggle, all four modes and volume. Close the panel to verify uninterrupted playback. Stop the track and listen for game music returning.
8. Quit with a track playing. Check for a clean stop and inspect the shutdown and mute-release messages. Reopen the game and check the last selection and preferences before starting audio again.
9. In both BUY and SELL, tap Space on a commodity and release it promptly. The dialog should focus the quantity. Press Space once without touching the mouse or arrows and type an amount. Repeat with a held selection key, a different item and a reopened dialog. The first press must open the dialog only. Check mouse entry, an empty edit, an over-limit edit and Esc. Enter must only set the quantity. Compare the total with the same amount set by arrows. Verify the search query survives closing the popup and that the controller can still adjust quantities. No purchase or sale is required.

## Offline preview

Open [navigation-search-mockup-v2.html](../offline/preview/navigation-search-mockup-v2.html) for sample locations. To preview the last system recorded in one Journal file, run these commands from the project directory after configuring the release preset.

```powershell
cmake --build --preset windows-release --target navigation_preview
$journal = Get-ChildItem "$env:USERPROFILE\Saved Games\Frontier Developments\Elite Dangerous\Journal*.log" |
  Sort-Object LastWriteTime -Descending | Select-Object -First 1
& ".\build\windows-release\Release\navigation_preview.exe" $journal.FullName
```

Open `build/navigation-preview.html` to search the recorded names. This local snapshot shows types because the Journal lacks current distances. Selection moves the preview's focus. The in-game list may include additional destinations or hide some through filters.

## Offline references

The runtime registers a second Button in the Navigation VBox when the cockpit movie is instantiated. The HTML prototype is a separate interaction reference.

The offline recognizer measures the original controls in saved captures for visual comparison. It is excluded from the runtime DLL. It cannot create or focus controls.

Build the replay tool and pass it edworld RGBA8 checkpoints with dimensions and row pitch in the filenames. The optional Python test uses Pillow and two local 2048×1173 RGBA8 captures with 8192-byte pitch, first with the list focused and then with SET FILTERS focused.

```powershell
cmake --build --preset windows-release --target panel_replay
$replay = ".\build\windows-release\Release\panel_replay.exe"
& $replay $listCapture $filterCapture
python tests/test_panel.py $replay $listCapture $filterCapture
```

Resampling tests cover surface sizes and padding only. Live FOV changes, other display configurations and modal visibility still require in-game validation.

## Native interface findings

Odyssey 4.5.0.0 (r337337/r0) has three separate groups of UI events. The following associations were observed in the executable on disk. The panel assignments are inferred from the surrounding controls.

| Candidate context | Filter event | Other events in the same function range |
| --- | --- | --- |
| Cockpit external panel (panel 1) | `SelectFilters`, `ResetFilters` | `ExternalOnPanel`, `LocationSelected`, `ShowGalaxyMap`, `ShowSystemMap` |
| Access UI, likely on foot | `OnNavigationFilterButtonSelected` | `OnCloseAccessUI`, `OnShuttleShortRangeSelected`, `OnNavigationClearFiltersSelected` |
| Internal panel | `SetFilterButton` | `InternalOnPanel`, `CargoSelected`, `MaterialSelected` |

Run the read-only check with Python 3 from this directory. Pass the installed game executable as the argument.

```powershell
python tools/check_navigation_events.py "$gameDir\EliteDangerous64.exe"
```

The check compares exact names and candidate references within x64 function ranges. It prints the executable hash and returns an inconclusive result if the expected grouping changes. The historical 4.5.0.0 executable has SHA-256 `acfbf3b2e497bb93390756dbb8c8e763982a22b14e790574a0f249bb1cbb18fd`. See the [game builds table](native-ui.md#reviewed-game-builds) for newer clients and automatic checks.

### Check the native event bindings

The optional check uses Capstone for offline instruction decoding. With Python 3.13, run the following from the project directory.

```powershell
py -3.13 -m pip install --only-binary=:all: --target build/ui-check-deps capstone==5.0.6
$env:PYTHONPATH = (Resolve-Path 'build/ui-check-deps').Path
py -3.13 -B tools/check_navigation_events.py --bindings "$gameDir\EliteDangerous64.exe"
```

On the reviewed build, each of the 52 external events and 40 access UI events has a repeated name reference followed by a distinct candidate handler within its group. The handlers for `SelectFilters`, `ResetFilters`, `ShowGalaxyMap`, `ShowSystemMap` and `ShowPlanetaryMap` have matching instruction patterns. The check compares instruction names only. The handlers can perform different actions.

Two callers of `SetDestinationData` use the same preceding helper. Its 18 visible field names include `filtersActive`, `destinationList` and `routeProgress`. The executable check covers event and data names. The cockpit movie supplies the control tree and focus order.
