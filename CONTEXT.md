# EDUI-Plus terminology

The **NAVIGATION** tab on cockpit panel 1 lists destinations in the current star system. Players can filter the list by category and then search by name.

## Location

A selectable destination in the Navigation list. Two locations can share a name. Use the original row ID to identify the selected destination.

## SET FILTERS

The game's native control for limiting the list by destination category. The × control clears the selected categories.

## SEARCH

The EDUI-Plus control that searches the current list by name. Clearing the query preserves active category filters.

## Search result

A location in the current list whose displayed name contains the query. Matching ignores case.

## Market search

BUY and SELL are separate lists in the station Commodities Market. The Black Market uses the same resource in sell-only mode. A query filters existing rows on the active side. An English alias can match a translated commodity using the game's current `Market.json`. The original row determines the transaction.

## Trade quantity

The number of tonnes selected in the station market's BUY or SELL dialog. While the player types, the field holds a draft. Enter applies a valid draft to the game's quantity control and updates the total. Esc discards it. Only the original BUY or SELL button completes the trade.

## Panel 4

HOME and PLAYLIST are two views of the same cockpit resource. HOME shows the active title and transport controls. The waveform tab opens PLAYLIST, where a pilot can browse sources, change volume or configure local playback.

## Source and selection

GalNet News is the game's own player. Galactic Radio (formerly Internet Radio) and Local Music are the two custom sources. Galactic Radio keeps the `network` configuration value. The source highlighted for browsing can differ from the audio currently playing. Highlighting a row never starts playback. A successful play request updates history only once playback is confirmed.

## Live stream and local track

A live station reconnects at the current broadcast. A local track is an MP3 or WAV file. Pause keeps its current position. RESTART replays a playing or paused track from zero. RESUME LAST POSITION controls what happens when selecting a track again. MODE controls what happens at the end of a track.

## Playback history

The local history stores up to 20 media identifiers with progress. It restores the last available selection without starting audio. It is separate from the editable [configuration](EDUI-Plus.ini.example).

## Offline preview

An interaction example built from sample data or a Journal file. It may differ from the destinations and distances currently shown in the cockpit.

## Screenshot replay

An offline layout and focus comparison based on a saved panel image.
