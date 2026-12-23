# EDUI-Plus

[简体中文](README.zh-CN.md) · **[Download the latest EDUI-Plus.dll](https://github.com/aie1123/EDUI-Plus/releases/latest/download/EDUI-Plus.dll)** · [v0.4.4 release notes](https://github.com/aie1123/EDUI-Plus/releases/tag/v0.4.4) · [Installation](#installation) · [Radio setup](#panel-4-radio-and-music) · [Report an issue](https://github.com/aie1123/EDUI-Plus/issues/new/choose)

**EDUI-Plus is a UI customization and enhancement mod for Elite Dangerous: Odyssey, currently in development.** It uses the game's native controls and focus navigation.

- **[Fleet Carrier Market](#manage-fleet-carrier-orders)** lets owners search commodities, type BUY and SELL prices and set the maximum stock for BUY orders.
- **Commodities Market** lets you [type an exact quantity](#type-a-quantity) when buying or selling at a station. You can also search the active BUY or SELL list, including Black Market sales.
- **Panel 4 → Playlist** adds six live stations, custom HTTPS streams and local MP3/WAV playback alongside GalNet News.
- **Panel 1 → Navigation** searches destinations within the current list and category filters.

> [!IMPORTANT]
> **Install [edloader](https://github.com/arturbac/edloader/releases) first.** Download only [EDUI-Plus.dll](https://github.com/aie1123/EDUI-Plus/releases/download/v0.4.4/EDUI-Plus.dll). ED-UP, edworld, EDBF, ReShade and the developer Probe are optional.

## In-game screenshots

### Commodities Market · Quantity entry

Press **Space** once or click the quantity, then type how many tonnes you want. The screenshot shows a draft of **6 tonnes** with a limit of **12**. Press **Enter** to update the total, then select **BUY** to complete the purchase.

![BUY COMMODITY dialog with 6 entered in the quantity field for The Waters of Shintara and a limit of 12 tonnes](docs/images/commodity-market-quantity.png)

### Panel 4 · Radio and music

Captured in Odyssey 4.5.0.2. The radio playlist shows [all six built-in stations](#panel-4-radio-and-music). The local tracks come from the player’s own music library.

| Home · GalNet News | Home · Live radio |
| --- | --- |
| ![Panel 4 Home showing the GalNet headline and 1:20 remaining](docs/images/panel-4-home-galnet.png) | ![Panel 4 Home showing Hutton Orbital Radio and the LIVE indicator](docs/images/panel-4-home-live-radio.png) |

| Playlist · Galactic Radio (shown with its previous name) | Playlist · Local music |
| --- | --- |
| ![Hutton Orbital Radio playing from the six built-in stations with Play on Foot enabled](docs/images/panel-4-playlist-internet-radio.png) | ![Local Music playing track 29 at 75% volume with the In Order icon, Resume Last Position and Play on Foot visible](docs/images/panel-4-playlist-local-music.png) |

### Market and Navigation search

Captured in Odyssey 4.5.0.1 with EDUI-Plus 0.3.13.

| Commodities Market · BUY | Commodities Market · SELL |
| --- | --- |
| ![Commodities Market with a BIO search and matching BUY result](docs/images/commodity-market-buy-search.png) | ![Commodities Market with a HEL search and matching SELL results](docs/images/commodity-market-sell-search.png) |

| Black Market | Ship Navigation |
| --- | --- |
| ![Black Market with the search field and native purple interface](docs/images/black-market-search.png) | ![Ship Navigation search beside the existing controls](docs/images/navigation-search.png) |

<a id="install-the-test-build"></a>

## Installation

Windows x64, flat-screen mode. The radio features were tested in **Odyssey 4.5.0.2 (r337764/r0)** with **edloader 1.4.0**. Keep Odyssey up to date through your launcher. VR is untested.

**Already using EDUI-Plus?** Close the game and replace the existing `plugins\EDUI-Plus.dll`. Keep `edloader.txt`, your configuration and playback history. See [what changed in v0.4.4](docs/release-0.4.4.md).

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

**Paste into search** · In Navigation, the Commodities Market, the Black Market or [Fleet Carrier management](#manage-fleet-carrier-orders), open SEARCH and press **Ctrl+V** to paste an English query. **Ctrl+A** selects the existing text. Pasting takes the first line, keeps printable ASCII and respects the 80-character limit. Price and quantity fields accept manual entry only.

EDUI-Plus labels, input hints and controller actions support English, French, German, Russian, Spanish (Spain), Portuguese (Brazil) and Simplified Chinese. **Use English search terms in every language.** Letters A–Z, digits, spaces and printable ASCII punctuation are supported. Results keep their original game text and IDs.

No INI is required. To choose a language manually, edit `config\EDUI-Plus.ini` under your edloader directory and restart the game.

```ini
[EDUI-Plus]
language = auto
```

- **Language** follows the current EDChs session, launcher language or current Journal header, with English as fallback. To force a language, use `en-GB`, `fr-FR`, `de-DE`, `ru-RU`, `es-ES`, `pt-BR` or `zh-CN`. Chinese characters require appropriate game fonts. [Contribute translations](l10n/README.md).
- **Compatibility checks run automatically.** After an Odyssey 4.5 update, the plugin can keep working without a new release if the required UI interfaces and panels still pass validation. If the shared interfaces cannot be verified, the original UI stays in place. Navigation, the market and panel 4 are checked separately. The market and Black Market share one resource. Offline tests covered a withheld 4.5.0.2 profile and simulated address changes. Future builds still need testing.

The optional [EDUI-Probe developer tool](src/probe/README.md) can run alongside EDUI-Plus. Regular players only need the EDUI-Plus line in edloader.

## Try Navigation search in the cockpit

1. While docked, open **panel 1 → NAVIGATION**. Find a visible destination and remember a few letters of its name.
2. Focus **SEARCH** and press **Space** once with default bindings. Type those letters. Matching rows should remain, with **DISTANCE** still visible. Matching ignores case. The search covers the current list only.
3. Use **Backspace** to delete a character. On an empty field it returns to SEARCH. **Esc** returns immediately. **Enter** moves to the results when available. Check that normal shortcuts work after you leave the field.
4. Apply a **SET FILTERS** category and try again. The **×** clear button should stay beside the filter control. Clearing the query should keep the category filter. Reopen the panel and check for a single SEARCH button.

**XInput controller** — Use your normal UI navigation and Select bindings. While editing, press Up on the controller to open the character row. Left and Right move focus, Up changes page, Select inserts a character and Down enters the results.

## Try search in the station market

Open **Commodities Market** or **Black Market** and focus **SEARCH** below **FILTERS**. Enter a commodity name to filter the currently selected **BUY** or **SELL** list. Switching between BUY and SELL applies the same query to that side's list. Select a result to view it with the game's regular market actions. Use the search button again to clear the query.

**Localized markets** · Try `POWER GEN` for Power Generators or `HYDROGEN` for Hydrogen Fuel. EDUI-Plus uses English commodity symbols and reads name pairs from the local `Market.json` when you open SEARCH. It keeps these aliases in memory. Only current game rows are filtered. Some English names differ from the commodity symbol, so coverage varies.

### Type a quantity

The station market's BUY or SELL dialog opens with the quantity selected. Press **Space** once with default bindings or click the number between the arrows. Type a whole number using the keyboard or numpad. The first digit replaces the selected quantity. **Enter** applies the quantity and returns to the arrows. **Esc** discards the edit. An empty or out-of-range value stays in the editor for correction.

Review the total before pressing **BUY** or **SELL** to trade. The original left and right controls still work. Cargo transfers and comparison lists keep their original controls.

## Manage Fleet Carrier orders

Open **Fleet Carrier Market → MANAGE** on your carrier. Choose **SEARCH** below **FILTERS** and type or paste an English name such as `GOLD`. Open a matching commodity to edit its order. The query stays in place when you close the order window.

- **BUY and SELL** · Enter a price in credits per tonne.
- **BUY** · Set the maximum stock you want on board. For example, if you have 30 t and want 100 t in total, enter **100**. That leaves room to buy 70 t.
- **SELL** · The game uses the stock on board and offers no separate quantity field.

Focus the price or stock control and press **Space** (default), or click the number between the arrows. Type a whole number. **Enter** accepts that field and **Esc** cancels the edit. Check the preview, then select **Apply** to submit the order settings.

You can still use the arrows. With a controller, press **Select** to edit, Up or Down to change a digit, Right to append a zero and Left to delete a digit. **Select** accepts the field and **Back** cancels.

## Panel 4 radio and music

In v0.4.4, **INTERNET RADIO** became **GALACTIC RADIO**. The `network` setting, station list and playback history stay the same.

Open **panel 4 → PLAYLIST** (the waveform tab on the far right) and choose **GalNet News**, **GALACTIC RADIO** or **LOCAL MUSIC**. Opening the list refreshes the catalog without starting playback. Choose a station or track to play it. Starting GalNet stops custom audio.

While custom audio is active, use the existing **HOME** or **PLAYLIST** controls for previous, play/pause and next. The middle button pauses or resumes local tracks and stops a live stream. The playlist's **− / +** buttons change custom volume in steps of five. The new controls use the same seven interface languages as search.

Closing panel 4 keeps your audio playing. Confirming a return to the main menu or quitting the game stops it.

**On foot** · By default, leaving your ship or SRV on foot pauses local music and disconnects live radio. Boarding a ship or SRV resumes the paused track or reconnects to the live broadcast. Taking a taxi leaves playback suspended. Manually paused or stopped audio stays silent. Switching directly to an SRV or ship-launched fighter keeps audio playing.

Select **PLAY ON FOOT** under either **GALACTIC RADIO** or **LOCAL MUSIC** to keep listening while walking. Both tabs share the same saved setting (`play_on_foot = 1` under `[Radio]`).

**Local music** · Choose **RESTART** beside **STOP** to play the current or paused track from the beginning. Under **PLAYBACK**, clear **RESUME LAST POSITION** to start each selection from the beginning. The play/pause button still resumes a paused track.

Press **Space** or controller **Select** on **MODE** to cycle through four options. The icon changes with the mode. Repeat One shows a 1 inside the loop.

| Mode | When the track ends |
| --- | --- |
| In order (default) | Advance through the list and stop after the last track. |
| Shuffle | Follow a shuffled order. Previous retraces that order. |
| Repeat all | Return to the first track after the last. |
| Repeat one | Replay this track. Previous and Next still change tracks. |

**Six stations are ready to play with just the DLL.** The first time you open the playlist, it starts on `network` at 35% volume. A station connects only when you play it. Streams are provided by third parties and may be unavailable. Playback uses Windows Media Foundation.

1. Radio Sidewinder
2. Hutton Orbital Radio
3. SomaFM - Deep Space One
4. SomaFM - Space Station Soma
5. SomaFM - Mission Control
6. SomaFM - Groove Salad

**Game music** · While a station or local track is audible, EDUI-Plus asks the game's Wwise audio engine to mute background music. It releases its own mute on pause, stop, playback failure or zero volume. This leaves the game's saved audio settings, voice and sound effects alone. The audible result depends on which sounds the game tags as background music.

**Optional settings** · Start with the [example configuration](EDUI-Plus.ini.example) or edit `config\EDUI-Plus.ini` in your edloader directory and save as UTF-8. Update existing sections in place. Replace the example URL and folder before use. Without a folder entry, the plugin looks for MP3 and WAV files directly in your Windows Music folder.

```ini
[Radio]
default_source = network
volume = 35
local_mode = sequential
resume_local = 1
play_on_foot = 0
include_default_stations = 1

[Radio.Station.1]
name = Example Radio
url = https://example.invalid/stream.mp3

[Radio.Folder.1]
name = Example Music
path = D:\Example\Music
```

Custom stations appear first in numerical order. A matching stream URL keeps your station's name and position. Set `include_default_stations = 0` under `[Radio]` to show only your stations. The plugin keeps the presets in memory and never copies them into your INI.

Add numbered sections (`.2`, `.3`, …) for more sources. Each station needs a name and a direct HTTPS audio stream. Folder names are optional. Use absolute local paths. The list supports up to 10,000 files. It skips subfolders, network shares, symbolic links and offline placeholders. Reopen PLAYLIST after edits to refresh the list. A malformed radio configuration keeps the last valid list for this session.

**After a restart** the panel remembers your volume, source (`network`, `local` or `galnet`), local playback mode (`sequential`, `shuffle`, `repeat_all` or `repeat_one`) and resume preference (`1` by default, `0` to disable). These controls update `[Radio]`. The selected source stays highlighted while you browse tracks.

The plugin keeps the 20 most recent custom items in `config\EDUI-Plus.radio-history.ini` using local identifiers and elapsed seconds. Each list returns to the last available item. Selecting a station rejoins the live stream. Nothing plays automatically on launch. Progress is saved about every five seconds and on pause or stop. Tracks with three seconds or less remaining start over. Close the game and remove only the history file to clear it.

## Using EDIHS with EDUI-Plus

EDIHS can replace panels 1 and 4 and hide Navigation search or the radio controls. To use its standalone window, close the game and back up `mods/edihs_config.json` in the game directory. Set `inject_panel_buttons` to `false` and leave `standalone_host_enabled` set to `true`. This removes the EDIHS buttons from panels 1 and 4. Use the EDIHS hotkey instead. The default F9 binding corresponds to `toggle_hotkey_vk` set to `120`. Restart after editing. EDDN reporting is a separate EDIHS setting.

## Report a test result

Open **Issues → New issue** in this repository. Include the EDUI-Plus, edloader and game versions, your resolution, FOV, input device and other active UI mods. Describe the steps, what you expected and what happened. Reports from different screen sizes and controllers are especially helpful.

If SEARCH or the playlist controls are missing, check `logs\edloader.log` for `EDUI-Plus.dll` in the chain, then check the latest launch in `logs\EDUI-Plus.log`. The paths are relative to your edloader directory.

| Log fragment | What it confirms |
| --- | --- |
| `replaced CockpitExternalPanel:gfx` | The game received the patched Navigation panel in memory. |
| `replaced TradeCargoMenu2:gfx` | The game received the shared market panel for station trades, the Black Market and carrier orders in memory. |
| `replaced CockpitInternalPanel2:gfx` | The game received the panel 4 resource. |
| `radio: playback request accepted` | The player received a selection. Check the volume and source if it stays silent. |
| `Wwise background music mute flag confirmed` | The game acknowledged the background music mute request. |
| `stopped for Journal Shutdown` or `stopped for confirmed quit` | The player received a stop request during exit. |
| `editor confirmed nonempty native text after filtering` | The field contained text after filtering. The plugin logs the event without the query. |
| `English commodity alias matched` | At least one row matched an English commodity symbol or alias. |
| `language: zh-CN (EDChs)` | Automatic detection selected Chinese for the session. |
| `compatibility: verified Odyssey 4.5 (compatible UI)` | The UI checks accepted an unlisted 4.5 build. Each panel is still checked when opened. |
| `expected Elite Dangerous Odyssey 4.5 client` | The client could not be identified as Odyssey 4.5. Include the build number in your report. |

Share only the relevant lines. Redact personal paths and commander names. Radio diagnostics omit media paths and stream URLs. Keep your INI, playback history, full logs, Journals, dumps and game assets private.

## Disable or uninstall

Close the game. To disable all EDUI-Plus features temporarily, save the following in `config\EDUI-Plus.ini` inside your edloader directory, or change the existing `enabled` value.

```ini
[EDUI-Plus]
enabled = 0
```

Set `enabled = 1` to re-enable it. To uninstall, remove only the `EDUI-Plus.dll` line from `edloader.txt` and the file `plugins\EDUI-Plus.dll`. Optionally remove `config\EDUI-Plus.ini` and `config\EDUI-Plus.radio-history.ini` to discard preferences and history. Restart the game.

## How the single DLL works

EDUI-Plus carries binary deltas for Navigation, the market and panel 4, along with the names and stream URLs of six public stations. The plugin rebuilds each panel in memory, checking the original resource, reconstructed content and available space before applying changes. The DLL excludes complete game movies, personal playlists and music files. Game files on disk stay unchanged.

This is an unofficial mod, unaffiliated with Frontier Developments. Review the [Elite Dangerous EULA](https://store.steampowered.com/eula/359320_eula_0) before use or distribution. Packaging a delta does not establish permission to redistribute game content.

## Roadmap

[v0.4.4](docs/release-0.4.4.md) adds Fleet Carrier market tools and Ctrl+V in search fields. A redesign of **System Map → Orrery View** for the current star system is under consideration.

## Project map

| Path | Purpose |
| --- | --- |
| [src](src/) | [Plugin architecture](src/README.md), [Navigation search](src/features/navigation_search/), [market search](src/features/market_search/), [quantity entry](src/features/quantity_input/) and [radio](src/features/radio/) |
| [tools](tools/) | Build the native panels and check the game's Navigation events |
| [l10n](l10n/) | Gettext catalogs and translation checks |
| [src/probe](src/probe/) | Optional developer DLL, standalone build and joint testing |
| [tests](tests/) | Search, radio playback, resource, loader and offline replay checks |
| [offline/preview](offline/preview/) | Journal reader and its HTML template |
| [offline/replay](offline/replay/) | Inspect saved Navigation frames |
| [docs](docs/) | [Native UI guide](docs/native-ui.md) and [project glossary](CONTEXT.md) |
| [third_party](third_party/) | Vendored build dependencies |

Keep local inputs `build/stock.cfx`, `build/ffdec/` and `build/ui-check-deps/` when cleaning generated files. Reference exports live in `build/references/`. Loader test runs go under `build/test-runs/loader/`. Keep the original game assets, local captures and generated packages out of Git.

## Build and checks

The [Windows build guide](docs/build.md) covers local inputs, generating all 21 panel variants, audio tests, in-game checks and single-DLL packaging. See the [native UI guide](docs/native-ui.md) for the control registration and troubleshooting workflow.

### Third-party notices

The DLL includes [MinHook](third_party/minhook/LICENSE.txt) at commit `c3fcafdc10146beb5919319d0683e44e3c30d537`, [libdeflate v1.24](https://github.com/ebiggers/libdeflate/blob/v1.24/COPYING) and [yyjson 0.12.0](https://github.com/ibireme/yyjson/blob/0.12.0/LICENSE). Their license texts are embedded as Windows RCDATA resources 101, 102 and 103 respectively.
