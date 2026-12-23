# EDUI-Plus source layout

| Path | Responsibility |
| --- | --- |
| [plugin](plugin/) | DLL entry point, D3D11 exports, Windows file metadata, and third-party notices |
| [runtime](runtime/) | One-time startup, edloader configuration, logging, and forwarding to the next renderer |
| [compatibility](compatibility/) | Reviewed profiles and automatic interface checks for other Odyssey 4.5 clients |
| [localization](localization/) | Session language selection for the [seven catalogs](../l10n/) |
| [probe](probe/) | Optional read-only developer observer and subscriber interface |
| [scaleform](scaleform/) | Game version checks, Scaleform resource lookup, and in-memory panel reconstruction |
| [features/navigation_search](features/navigation_search/) | Navigation search, keyboard input, controller support, and focus management |
| [features/market_search](features/market_search/) | BUY and SELL list filtering, search controls, and English aliases for localized commodities |
| [features/quantity_input](features/quantity_input/) | Native integer editor for explicitly registered quantity controls |
| [features/radio](features/radio/) | Panel 4 playlist, Home player, station and file catalog, and Windows audio playback |

## Where to change Navigation search

- **Button placement and event registration** live in [patch_scaleform.py](../tools/patch_scaleform.py). It applies the changes to a local export of the game's panel and input skin.
- **Search behavior** lives in [search_panel.as.inc](features/navigation_search/search_panel.as.inc). The ActionScript handles opening and closing the field, text editing, name matching, the controller character row, and focus.
- **Windows input** lives in [search_keyboard.cpp](features/navigation_search/search_keyboard.cpp). The native code and ActionScript communicate through the `EDUI-Plus.Search.*` requests. Use `OpenQuery` for search with Ctrl+V and `Open` for numeric entry. Keep the request names in sync.

## Where to change market search

- [patch_market.py](../tools/patch_market.py) registers the control below FILTERS. [market_search.as.inc](features/market_search/market_search.as.inc) manages the editor and [market_list.as.inc](features/market_search/market_list.as.inc) filters station BUY and SELL rows and the combined Fleet Carrier MANAGE list without changing their IDs.
- [market_aliases.cpp](features/market_search/market_aliases.cpp) reads local commodity pairs for English queries on translated lists. Keep matching scoped to rows the game supplies.

## Trade quantities

In [Fleet Carrier Market](../docs/fleet-carrier-market.md), `FleetCarrierBuySellData` exposes `buySellPriceStepper` for both sides and `minMaxStockStepper` for BUY. Accepting an edit updates the preview. The original Apply button submits the order.

[quantity_editor.as.inc](features/quantity_input/quantity_editor.as.inc) binds an editor to each supported integer stepper. The station trade dialog uses `GeneralBuySellData.stockStepper`. The editor uses the existing input bridge while the search field is inactive. The draft stays separate from the stepper until the player applies it. The game still calculates totals, checks funds and owns the transaction.

The market sets `waitForSelectAnimation` to false on `MarketItem` so releasing Space during the row animation still clears the native pressed state. The station trade popup focuses its quantity stepper once per opening. [The input replay](../tests/test_quantity.mjs) checks quick releases and real repeats against the exported input manager. Keep the transaction button's original selection behavior.

For another popup, verify its change events and commit behavior first. Register its specific control, provide a `canEditQuantity(step)` check and cancel edits when the data or view changes. The market comparison selector indexes locations. Carrier management sends live updates and panel 4 transfers use separate controls.

## Panel 4 radio and music

- [radio_playlist.as.inc](features/radio/radio_playlist.as.inc) adds source, volume and track controls to `AudioPanel`. [radio_home.as.inc](features/radio/radio_home.as.inc) routes the existing `AudioPlayer` controls to active custom audio. Both retain GalNet events.
- [history.cpp](features/radio/history.cpp) stores the last 20 custom media identifiers and local positions beside the INI. The worker matches those identifiers to the current catalog before restoring focus. A fresh session always starts silent.
- [bridge.cpp](features/radio/bridge.cpp) handles `EDUI-Plus.Radio.*` requests. [catalog.cpp](features/radio/catalog.cpp) reads the [optional UTF-8 configuration](../README.md#panel-4-radio-and-music) and scans local folders. [player.cpp](features/radio/player.cpp) coordinates catalog refresh and playback. [audio.cpp](features/radio/audio.cpp) runs Windows Media Foundation playback on a worker thread. Media paths and URLs stay out of the UI and diagnostics.
- [game_music.cpp](features/radio/game_music.cpp) uses the host's optional Wwise exports to mute background music during audible playback. The worker restores only its own mute. [test_radio_audio.cpp](../tests/test_radio_audio.cpp) provides matching test exports. Confirm actual music routing in the game.
- [session_journal.h](runtime/session_journal.h) locates the current session for language detection and [playback_journal.h](features/radio/playback_journal.h). The catalog worker reads appended records during playback, connection attempts and automatic suspension. Unless `play_on_foot` is enabled, `Disembark` pauses local tracks or disconnects a live stream. Only a non-taxi `Embark` resumes automatically suspended audio. Direct vehicle changes leave playback alone. Journal `Shutdown` and confirmed menu quits both stop audio and cancel retries and automatic advancement.
- [build_radio_resource.py](../tools/build_radio_resource.py) patches both classes in `CockpitInternalPanel2:gfx` and verifies them after recompilation. Edit [radio translations](../l10n/radio/) and run [build_localized_panels.py](../tools/build_localized_panels.py) to regenerate all seven languages.

## How the DLL loads the panels

1. [proxy.cpp](plugin/proxy.cpp) forwards device creation through [runtime.cpp](runtime/runtime.cpp), which reads edloader settings and initializes the enabled plugin once.
2. [scaleform_resource_patch.cpp](scaleform/scaleform_resource_patch.cpp) checks the game executable and sets up resource lookup and keyboard input.
3. On each target resource request, the plugin verifies the original bytes, applies the selected language's delta in memory and checks the result before updating that panel. A mismatch leaves that panel intact. The game creates the controls and handles layout.

Follow the [build and test steps](../docs/build.md#build-and-checks) after moving files. Keep [CMake sources](../CMakeLists.txt) and the [resource test](../tests/test_resource.cpp) aligned. Rebuild all locale deltas after panel or translation edits. The controller uses button indices for actions in every language. Search text stays printable ASCII.
