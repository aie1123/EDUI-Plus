"""Strict, offline PO labels for the native radio controls."""
import re
import unicodedata

from localization import DIRECTORY, LOCALES, _entries

RADIO = DIRECTORY / "radio"
# Character budgets catch gross overflow before testing the actual game font.
LIMITS = {
    "source": 10, "galnet": 16, "network": 16, "local": 16, "volume": 12, "live": 10,
    "stop": 10, "connecting": 14, "retry": 16, "empty_network": 48, "empty_local": 48,
    "failed": 24, "paused": 12, "stopped": 14, "playing": 14, "now": 24,
    "unavailable": 24, "loading": 12,
    "restart": 10, "playback": 18, "mode": 8, "resume": 22, "on_foot": 22,
    "sequential": 12, "shuffle": 12, "repeat_all": 12, "repeat_one": 12,
}
REQUIRED = {"galnet": ("GalNet",), "empty_network": ("EDUI-Plus.ini",), "empty_local": ("MP3", "WAV")}


def _read(path, english=None):
    entries = _entries(path)
    header, fuzzy = next(entries, ({}, False))
    if (fuzzy or set(header) != {"msgid", "msgstr"} or header["msgid"] or
            "charset=utf-8" not in header["msgstr"].lower()):
        raise ValueError(f"{path}: missing or invalid UTF-8 header")
    if english is not None:
        language = re.search(r"(?m)^Language:[ \t]*(\S+)[ \t]*$", header["msgstr"])
        if not language or language[1].replace("_", "-") != path.stem:
            raise ValueError(f"{path}: Language does not match filename")

    labels = {}
    for fields, fuzzy in entries:
        key = fields.get("msgctxt")
        if key not in LIMITS or key in labels or fuzzy or set(fields) != {"msgctxt", "msgid", "msgstr"}:
            raise ValueError(f"{path}: missing, duplicate, unknown or fuzzy context {key!r}")
        text = fields["msgid"]
        if english is None:
            if fields["msgstr"]:
                raise ValueError(f"{path}: unexpected translation in template for {key}")
        else:
            if text != english[key]:
                raise ValueError(f"{path}: outdated translation for {key}")
            text = fields["msgstr"]
        # Direct insertion in double-quoted AS3 and XML attributes.
        if (not text or text != text.strip() or not unicodedata.is_normalized("NFC", text)
                or any(not (ch.isalpha() or ch in " .-0123456789") for ch in text)
                or any(word not in text for word in REQUIRED.get(key, ()))):
            raise ValueError(f"{path}: invalid text or missing literal for {key}")
        if sum(2 if unicodedata.east_asian_width(ch) in "WF" else 1 for ch in text) > LIMITS[key]:
            raise ValueError(f"{path}: {key} exceeds its label budget")
        labels[key] = text
    if missing := LIMITS.keys() - labels.keys():
        raise ValueError(f"{path}: missing contexts {sorted(missing)}")
    return {key: labels[key] for key in LIMITS}


def radio_labels(locale):
    """Build only fully translated panels. Unknown locales are a build error."""
    if locale not in LOCALES:
        raise ValueError(f"Unsupported radio locale {locale!r}")
    english = _read(RADIO / "radio.pot")
    return english if locale == "en-GB" else _read(RADIO / f"{locale}.po", english)


if __name__ == "__main__":
    for locale in LOCALES:
        print(f"PASS {locale}: {len(radio_labels(locale))} radio labels")
