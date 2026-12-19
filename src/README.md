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

## Where to change Navigation search

- **Button placement and event registration** live in [patch_scaleform.py](../tools/patch_scaleform.py). It applies the changes to a local export of the game's panel and input skin.
- **Search behavior** lives in [search_panel.as.inc](features/navigation_search/search_panel.as.inc). The ActionScript handles opening and closing the field, text editing, name matching, the controller character row, and focus.
- **Windows input** lives in [search_keyboard.cpp](features/navigation_search/search_keyboard.cpp). The native code and ActionScript communicate through the `EDUI-Plus.Search.*` requests. Keep the request names in sync.

## How the DLL loads the panel

1. [proxy.cpp](plugin/proxy.cpp) forwards device creation through [runtime.cpp](runtime/runtime.cpp), which reads edloader settings and initializes the enabled plugin once.
2. [scaleform_resource_patch.cpp](scaleform/scaleform_resource_patch.cpp) checks the game executable and sets up resource lookup and keyboard input.
3. When the game requests the cockpit panel, the plugin verifies the original bytes, applies the compiled delta in memory, and checks the result before updating the panel. The game creates the controls and handles layout.

Follow the [build and test steps](../README.md#build-and-checks) after moving files. Keep [CMake sources](../CMakeLists.txt) and the [resource test](../tests/test_resource.cpp) aligned. Rebuild all locale deltas after panel or translation edits. The controller uses button indices for actions in every language. Search text stays printable ASCII.
