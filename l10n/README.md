# Translating EDUI-Plus

The plugin ships seven interface languages. English comes from the templates. Each template has six matching UTF-8 PO files for French, German, Russian, Spanish (Spain), Portuguese (Brazil) and Simplified Chinese.

| Controls | English source | Translated files | Labels per language |
| --- | --- | --- | --- |
| Navigation and market search | [edui-plus.pot](edui-plus.pot) | `l10n/<locale>.po` | 9 |
| Panel 4 HOME and PLAYLIST | [radio.pot](radio/radio.pot) | `l10n/radio/<locale>.po` | 27 |

## Editing a translation

1. Edit `msgstr`. Preserve `msgctxt`, the English `msgid` and the language header. Use NFC text without leading or trailing spaces. Remove `fuzzy` after reviewing each translation.
2. Keep button labels compact. Translated search prompts should tell players to type English terms. Input stays printable ASCII in every language. Keep the distinction between clearing a query and deleting one character.
3. In radio labels preserve `GalNet`, `EDUI-Plus.ini`, `MP3` and `WAV` where required. Distinguish restarting the current track from resuming a saved position. Check [the width and literal rules](../tools/radio_text.py) for each context. The plugin displays station names and filenames as supplied.

## Verification

Run from the repository root with Python 3.13. The catalog checks do not need game files.

```powershell
py -3.13 -B tools/localization.py
py -3.13 -B tests/test_localization.py
py -3.13 -B tools/radio_text.py
py -3.13 -B tests/test_radio_text.py
```

Release builds require all 36 labels in each language. Follow the [build guide](../docs/build.md#build-and-checks) to regenerate all three panels in seven languages and test the exported scripts. Keep game assets and generated exports local.

Check the Navigation and market buttons, controller row, source names, RESTART, playback mode, RESUME LAST POSITION and PLAY ON FOOT checkboxes in game. Width checks alone cannot verify game fonts or clipping. Simplified Chinese requires compatible game fonts.
