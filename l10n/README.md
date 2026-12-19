# Translating the native search controls

The English text lives in [edui-plus.pot](edui-plus.pot). The six UTF-8 PO files translate the labels, input hints and controller actions. These strings leave the game's own translations unchanged. Players enter English search terms in every language, including numbers, spaces and punctuation.

1. Edit the `msgstr` values in your language's PO file. Keep each `msgctxt` key and English `msgid` intact. Use the comments above each entry to distinguish deleting a character from clearing the search.
2. Use compact uppercase labels where appropriate. Tell players to type English names in both input hints. The supported text includes letters, spaces, periods and parentheses. Keep the text in NFC form. Remove a `fuzzy` flag once you have reviewed the translation.
3. Run the following commands from the repository root. These checks need only Python 3.13.

```powershell
py -3.13 -B tools/localization.py
py -3.13 -B tests/test_localization.py
```

The release checks require all nine translations per language. Draft builds can use `load_catalog(locale, strict=False)` to preview translations with English fallback for missing, outdated or fuzzy entries.

Maintainers should follow the [build instructions](../README.md#build-and-checks) to rebuild both panels. Width estimates in Python cannot verify in-game fonts or clipping. Check the cockpit button, market button and controller row in game. Keep the game assets and generated exports local.
