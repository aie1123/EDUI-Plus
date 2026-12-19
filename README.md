# EDUI-Plus

**EDUI-Plus is a mod for customizing and enhancing the Elite Dangerous user interface. It is currently in development.**

EDUI-Plus adds native search to your ship's **Navigation** panel and station **Commodities Market**. In the market, search filters the active **BUY** or **SELL** commodity list. It also works in the **Black Market**. The search uses Elite's native interface controls and input.

[简体中文安装与测试指南](README.zh-CN.md) · [Developer guide](#build-and-checks)

## In-game screenshots

Captured in Odyssey 4.5.0.1 with EDUI-Plus 0.3.13. They show the native market search in BUY, SELL, Black Market, and Navigation.

| Commodities Market · BUY | Commodities Market · SELL |
| --- | --- |
| ![Commodities Market with a BIO search and matching BUY result](docs/images/commodity-market-buy-search.png) | ![Commodities Market with a HEL search and matching SELL results](docs/images/commodity-market-sell-search.png) |

| Black Market | Ship Navigation |
| --- | --- |
| ![Black Market with the search field and native purple interface](docs/images/black-market-search.png) | ![Ship Navigation search beside the existing controls](docs/images/navigation-search.png) |

## Roadmap

- **Custom radio** — explore an in-game radio feature with configurable stations and playback controls.
- **System Map Orrery View** — explore a redesign of the existing Orrery View, using the concept art as a visual direction while retaining the game's system-map context.

These are development directions. Their implementation details and release timing are not set.

> [!IMPORTANT]
> **[edloader](https://github.com/arturbac/edloader) is required. Install it first.** EDUI-Plus uses edloader's plugin chain. Without edloader, SEARCH stays off. ED-UP, edworld, EDBF and ReShade are optional.

## Install the test build

**Target** · Windows x64, flat-screen mode. Keep Odyssey up to date through your launcher. We tested EDUI-Plus 0.3.16 on **Odyssey 4.5.0.2 (r337764/r0)**. The plugin automatically checks compatibility after Odyssey 4.5 updates. VR is untested.

1. Close the game. Install [edloader from its releases](https://github.com/arturbac/edloader/releases) using the [edloader installation guide](https://github.com/arturbac/edloader/blob/main/doc/users.md#install). If edloader works already, keep your setup. Avoid overwriting another mod's `d3d11.dll`.
2. Open [Releases](https://github.com/aie1123/EDUI-Plus/releases) and download **`EDUI-Plus.dll`** from **Assets** on the newest release that includes it. GitHub's **Source code** archives are for developers.
3. In File Explorer, open `%USERPROFILE%\edloader` or your custom edloader directory. Back up `edloader.txt` and any previous plugin files outside `plugins`. Copy **only** `EDUI-Plus.dll` into `plugins`. No CFX, INI, developer tools or separate codec are needed. Keep the DLL's original name.
4. Open or create `edloader.txt` in that edloader directory. Add `EDUI-Plus.dll` on its own line **once**. Keep all other entries in their existing order. Save the file and restart the game.

For a new installation with only EDUI-Plus, `edloader.txt` contains one line.

```text
EDUI-Plus.dll
```

If you already use edworld, keep its line and add EDUI-Plus below it.

```text
edworld.dll
EDUI-Plus.dll
```

**Upgrading from EDUI+** — Replace the existing `EDUI+.dll` entry in place. Move the old DLL and `EDUI+_cockpit.cfx` outside `plugins`. If you customized `config\edui.ini`, migrate its settings to `config\EDUI-Plus.ini` under `[EDUI-Plus]`. Leave `next_dll` empty for normal edloader chaining.

## Language and compatibility

EDUI-Plus labels, input hints and controller actions support English, French, German, Russian, Spanish (Spain), Portuguese (Brazil) and Simplified Chinese. **Use English search terms in every language.** Letters A–Z, digits, spaces and printable ASCII punctuation are supported. Results keep their original game text and IDs.

No INI is required. To choose a language manually, edit `config\EDUI-Plus.ini` under your edloader directory and restart the game.

```ini
[EDUI-Plus]
language = auto
```

- **Language** follows the current EDChs session, launcher language or current Journal header, with English as fallback. To force a language, use `en-GB`, `fr-FR`, `de-DE`, `ru-RU`, `es-ES`, `pt-BR` or `zh-CN`. Chinese characters require appropriate game fonts. [Contribute translations](l10n/README.md).
- **Compatibility checks run automatically.** After an Odyssey 4.5 update, the plugin can keep working without a new release if the required UI interfaces and panels still pass validation. If the shared interfaces cannot be verified, the original UI stays in place. Navigation and the market are checked separately. The market and Black Market share one resource. Offline tests covered a withheld 4.5.0.2 profile and simulated address changes. Future builds still need testing.

The optional [EDUI-Probe developer tool](src/probe/README.md) can run alongside EDUI-Plus. Regular players only need the EDUI-Plus line in edloader.

## Try Navigation search in the cockpit

1. While docked, open **panel 1 → NAVIGATION**. Find a visible destination and remember a few letters of its name.
2. Focus **SEARCH** and press **Space** once with default bindings. Type those letters. Matching rows should remain, with **DISTANCE** still visible. Matching ignores case. The search covers the current list only.
3. Use **Backspace** to delete a character. On an empty field it returns to SEARCH. **Esc** returns immediately. **Enter** moves to the results when available. Check that normal shortcuts work after you leave the field.
4. Apply a **SET FILTERS** category and try again. The **×** clear button should stay beside the filter control. Clearing the query should keep the category filter. Reopen the panel and check for a single SEARCH button.

**XInput controller** — Use your normal UI navigation and Select bindings. While editing, press Up on the controller to open the character row. Left and Right move focus, Up changes page, Select inserts a character and Down enters the results.

## Try search in the station market

Open **Commodities Market** or **Black Market** and focus **SEARCH** below **FILTERS**. Enter a commodity name to filter the currently selected **BUY** or **SELL** list. Switching between BUY and SELL applies the same query to that side's list. Select a result to view it with the game's regular market actions. Use the search button again to clear the query. Carrier management lists are not part of the current market search.

**Localized markets** · Try `POWER GEN` for Power Generators or `HYDROGEN` for Hydrogen Fuel. EDUI-Plus uses English commodity symbols and reads name pairs from the local `Market.json` when you open SEARCH. It keeps these aliases in memory. Only current game rows are filtered. Some English names differ from the commodity symbol, so coverage varies.

## Using EDIHS with EDUI-Plus

Both mods can replace the cockpit panel. To keep EDUI-Plus Navigation search, close the game and back up `mods/edihs_config.json` in the game directory. Set `inject_panel_buttons` to `false` and leave `standalone_host_enabled` set to `true`. This removes the EDIHS buttons from panels 1 and 4. Use the EDIHS hotkey instead. The default F9 binding corresponds to `toggle_hotkey_vk` set to `120`. Restart after editing. EDDN reporting is a separate EDIHS setting.

## Report a test result

Open **Issues → New issue** in this repository. Include the EDUI-Plus, edloader and game versions, your resolution, FOV, input device and other active UI mods. Describe the steps, what you expected and what happened. Reports from different screen sizes and controllers are especially helpful.

If SEARCH is missing, check `logs\edloader.log` for `EDUI-Plus.dll` in the chain, then check the latest launch in `logs\EDUI-Plus.log`. The paths are relative to your edloader directory.

| Log fragment | What it confirms |
| --- | --- |
| `replaced CockpitExternalPanel:gfx` | The game received the patched Navigation panel in memory. |
| `replaced TradeCargoMenu2:gfx` | The game received the patched commodities and Black Market panel in memory. |
| `editor confirmed nonempty native text after filtering` | The field contained text after filtering. The plugin logs the event without the query. |
| `English commodity alias matched` | At least one row matched an English commodity symbol or alias. |
| `language: zh-CN (EDChs)` | Automatic detection selected Chinese for the session. |
| `compatibility: verified Odyssey 4.5 (compatible UI)` | The UI checks accepted an unlisted 4.5 build. Each panel is still checked when opened. |
| `expected Elite Dangerous Odyssey 4.5 client` | The client could not be identified as Odyssey 4.5. Include the build number in your report. |

Share only the relevant lines. Redact personal paths and commander names. Keep full logs, Journals, dumps and game assets private.

## Disable or uninstall

Close the game. To disable SEARCH temporarily, save the following in `config\EDUI-Plus.ini` inside your edloader directory, or change the existing `enabled` value.

```ini
[EDUI-Plus]
enabled = 0
```

Set `enabled = 1` to re-enable it. To uninstall, remove only the `EDUI-Plus.dll` line from `edloader.txt` and the file `plugins\EDUI-Plus.dll`. The optional INI can be removed too. Restart the game.

## How the single DLL works

EDUI-Plus carries binary deltas for the cockpit Navigation and station market panels. It uses the player's original resources in memory to build the modified panels. It checks each original resource, reconstructed content and available space before applying changes. The DLL contains no complete game movie and leaves game files on disk unchanged.

This is an unofficial mod, unaffiliated with Frontier Developments. Review the [Elite Dangerous EULA](https://store.steampowered.com/eula/359320_eula_0) before use or distribution. Packaging a delta does not establish permission to redistribute game content.

## Project map

| Path | Purpose |
| --- | --- |
| [src](src/) | [Plugin architecture](src/README.md), [Navigation search](src/features/navigation_search/) and market search |
| [tools](tools/) | Build both native panels and check the game's Navigation events |
| [l10n](l10n/) | Gettext catalogs and translation checks |
| [src/probe](src/probe/) | Optional developer DLL, standalone build and joint testing |
| [tests](tests/) | Navigation and market search, resource, loader and offline replay checks |
| [offline/preview](offline/preview/) | Journal reader and its HTML template |
| [offline/replay](offline/replay/) | Inspect saved Navigation frames |
| [docs](docs/) | [Native UI guide](docs/native-ui.md) and [project glossary](CONTEXT.md) |
| [third_party](third_party/) | Vendored build dependencies |

Keep local inputs `build/stock.cfx`, `build/ffdec/` and `build/ui-check-deps/` when cleaning generated files. Reference exports live in `build/references/`. Loader test runs go under `build/test-runs/loader/`. Keep the original game assets, local captures and generated packages out of Git.

## Native controls

The in-game search controls use Elite's native Scaleform components. Navigation adds SEARCH beside SET FILTERS. The station market adds SEARCH below FILTERS and keeps the BUY/SELL toggles and filter dialog intact. The game owns layout, highlighting, focus traversal and activation. Leave each panel untouched when its resource check fails. No overlay, texture patch, simulated input or replacement of an existing filter action is used.

Acceptance requires the following checks in the game.

1. SEARCH appears once beneath SET FILTERS, including after switching tabs or reopening the panel. Its label sits above its icon.
2. Keyboard and controller navigation traverse SET FILTERS, SEARCH and GALAXY MAP in both directions. Each control retains its own action.
3. Back from search restores focus to SEARCH. The original filter dialog and other tabs work independently.
4. The game keeps controls aligned across FOV, resolution and aspect ratio changes.
5. In the station market, a query filters the active BUY or SELL list and result selection keeps the original commodity ID and market action.

## Offline preview

Open [navigation-search-mockup-v2.html](offline/preview/navigation-search-mockup-v2.html) for sample locations. To preview the last system recorded in one Journal file, run these commands from the project directory after configuring the release preset.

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

The check compares exact names and candidate references within x64 function ranges. It prints the executable hash and returns an inconclusive result if the expected grouping changes. The reviewed executable has SHA-256 `acfbf3b2e497bb93390756dbb8c8e763982a22b14e790574a0f249bb1cbb18fd`. The resource lookup additionally requires a unique matching signature at the reviewed RVA.

### Check the native event bindings

The optional check uses Capstone for offline instruction decoding. With Python 3.13, run the following from the project directory.

```powershell
py -3.13 -m pip install --only-binary=:all: --target build/ui-check-deps capstone==5.0.6
$env:PYTHONPATH = (Resolve-Path 'build/ui-check-deps').Path
py -3.13 -B tools/check_navigation_events.py --bindings "$gameDir\EliteDangerous64.exe"
```

On the reviewed build, each of the 52 external events and 40 access UI events has a repeated name reference followed by a distinct candidate handler within its group. The handlers for `SelectFilters`, `ResetFilters`, `ShowGalaxyMap`, `ShowSystemMap` and `ShowPlanetaryMap` have matching instruction patterns. The check compares instruction names only. The handlers can perform different actions.

Two callers of `SetDestinationData` use the same preceding helper. Its 18 visible field names include `filtersActive`, `destinationList` and `routeProgress`. The executable check covers event and data names. The cockpit movie supplies the control tree and focus order.

## Build and checks

These steps are for developers. The Windows x64 build uses Visual Studio 2022 with Desktop development with C++, Windows SDK, CMake 3.25+, Python 3.13, zopfli 0.4.3, Node.js, Java and FFDec 26.6.0 with playerglobal.

Start with a local copy of the reviewed stock cockpit CFX v12 at `build/stock.cfx`, the reviewed Odyssey 4.5.0.1 `TradeCargoMenu2:gfx` CFX at `build/references/TradeCargoMenu2_stock.cfx`, and FFDec at `build/ffdec/ffdec-cli.jar`. The repository omits game resources and their extraction step. Use resources from your own matching game installation. Run in PowerShell from this repository. Set `$gameDir` to the directory containing `EliteDangerous64.exe`, `$marketStock` to the local market CFX path, and `$loaderDll` to the actual edloader DLL you installed. The example uses edloader's default name. If another mod owns that filename, supply the path to edloader's own DLL.

```powershell
$gameDir = 'D:\SteamLibrary\steamapps\common\Elite Dangerous\Products\elite-dangerous-odyssey-64'
$marketStock = 'build\references\TradeCargoMenu2_stock.cfx'
$loaderDll = Join-Path $gameDir 'd3d11.dll'
py -3.13 -m pip install --target build/ui-check-deps zopfli==0.4.3
py -3.13 -B tests/test_localization.py
py -3.13 -B tools/build_localized_panels.py --market-stock $marketStock
py -3.13 -B tests/test_panel_locales.py
cmake --preset windows-release
cmake --build --preset windows-release --target EDUI-Plus test_resource test_localized_panels
& '.\build\windows-release\Release\test_localized_panels.exe' build\stock.cfx $marketStock build\native-package
& '.\build\windows-release\Release\test_resource.exe' --check-compatibility "$gameDir\EliteDangerous64.exe"
& '.\build\windows-release\Release\test_resource.exe' "$gameDir\EliteDangerous64.exe" build\stock.cfx 'build\native-package\EDUI-Plus_cockpit.cfx' $marketStock 'build\native-package\EDUI-Plus_market.cfx'
cmake --install build/windows-release --config Release --prefix build/release
py -3.13 -B tests/test_release.py --market-stock $marketStock
py -3.13 -B tests/test_loader.py $loaderDll
py -3.13 -B tests/test_loader.py $loaderDll --disabled
py -3.13 -B tests/test_loader.py $loaderDll --compatible
py -3.13 -B tests/test_loader.py $loaderDll --old-ini
py -3.13 -B tests/test_loader.py $loaderDll --without-loader
```

Regenerate all 14 deltas after editing panels or translations. The builder verifies each original hash, imports the modified classes, preserves the trailer and verifies each translated label on readback. Only deltas go into the DLL. The optional `--check-compatibility` diagnostic deliberately hides every profile to exercise the 4.5.0.2 interface checks. Historical profiles provide regression fixtures and a fast path for exact matches. CMake verifies SHA-256 for libdeflate and yyjson. Offline builds can cache their archives at `build/libdeflate-v1.24.tar.gz` and `build/yyjson-0.12.0.tar.gz`.

The resource test checks the reviewed executable, keyboard routing and a byte-for-byte comparison between the reconstructed and reference panels after decompression. The release test checks the staged file and notices. WARP runs in separate processes and tests loading, disabling and the missing-loader fallback. These checks leave game timing, input focus and layout for [in-game testing](#try-navigation-search-in-the-cockpit).

For a pre-release, attach only **`build/release/EDUI-Plus.dll`**. Include its SHA-256 and the tested game and edloader versions in the release notes. Keep `build/native-package/` and all game files local.

### Third-party notices

The DLL includes [MinHook](third_party/minhook/LICENSE.txt) at commit `c3fcafdc10146beb5919319d0683e44e3c30d537`, [libdeflate v1.24](https://github.com/ebiggers/libdeflate/blob/v1.24/COPYING) and [yyjson 0.12.0](https://github.com/ibireme/yyjson/blob/0.12.0/LICENSE). Their license texts are embedded as Windows RCDATA resources 101, 102 and 103 respectively.
