# EDUI-Plus 0.3.13

This development release adds native search to the station Commodities Market and Black Market.

## Changes

- Added a SEARCH control below FILTERS, using Elite's native Scaleform controls.
- Filtered the active BUY or SELL commodity list as the query changes.
- Kept the selected market mode, original commodity rows, IDs, and transaction actions.
- Reused the shared market movie in Black Market and retained its purple styling and original sell-only behavior.
- Kept market management mode outside the search filter.
- Preserved the existing cockpit Navigation search.

## Tested

- Elite Dangerous Odyssey 4.5.0.1 (r337574/r0), flat-screen mode.
- edloader 1.4.0.
- In-game Navigation, Commodities Market BUY and SELL, and Black Market search.
- Keyboard text input, mode switching, filtering, and clearing.

VR and carrier management search are not verified.

## Install

Install **edloader** first. Download `EDUI-Plus.dll` from this release and follow the player instructions in [README.md](../README.md#install-the-test-build). Keep the loader order used by your other plugins and place EDUI-Plus after edworld when both are installed.

The release contains one file, `EDUI-Plus.dll`. Game resource captures and generated CFX files are not included.
