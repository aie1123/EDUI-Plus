"""Build-time gettext catalogs for the native panels. Run directly for the release checks."""
import json
from pathlib import Path
import re
import unicodedata

DIRECTORY = Path(__file__).resolve().parents[1] / "l10n"
LOCALES = ("en-GB", "fr-FR", "de-DE", "ru-RU", "es-ES", "pt-BR", "zh-CN")
# Early warnings for fixed-width controls. Verify actual font metrics in game.
LIMITS = {"search": 8, "clear_search": 16, "locations": 40, "commodities": 40,
          "space": 7, "del": 5, "next": 6, "results": 9, "back": 6}


def _entries(path):
    """Read the singular UTF-8 PO subset used here, including editor-wrapped strings."""
    text = path.read_text(encoding="utf-8-sig")
    for block in re.split(r"\n[ \t]*\n", text.strip()):
        fields = {}
        flags = set()
        current = None
        for line in block.splitlines():
            line = line.strip()
            if line.startswith("#,"):
                flags.update(flag.strip() for flag in line[2:].split(","))
            if not line or line.startswith("#"):
                continue
            entry = re.fullmatch(r'(msgid|msgstr|msgctxt)\s+(".*")', line)
            if entry:
                current, line = entry.groups()
                if current in fields:
                    raise ValueError(f"{path}: duplicate {current}")
                fields[current] = ""
            if not current or not line.startswith('"'):
                raise ValueError(f"{path}: unsupported PO syntax {line!r}")
            # PO editors can wrap UTF-8 strings. Keep the on-disk text unescaped
            # except for line endings in metadata. No plural or format strings.
            if "\\" in line and not (fields.get("msgid") == "" and current == "msgstr"):
                raise ValueError(f"{path}: unexpected escape in {current}")
            try:
                fields[current] += json.loads(line)
            except json.JSONDecodeError as error:
                raise ValueError(f"{path}: invalid quoted PO string {line!r}") from error
        if fields:
            yield fields, "fuzzy" in flags


def _validate(path, key, text):
    # Labels appear in both double-quoted AS3 and XML attributes. No format slots.
    if (text != text.strip() or not unicodedata.is_normalized("NFC", text)
            or any(not (ch.isalpha() or ch in " .()（）") for ch in text)):
        raise ValueError(f"{path}: unsafe or malformed label for {key}")
    width = sum(2 if unicodedata.east_asian_width(ch) in "WF" else 1 for ch in text)
    if width > LIMITS[key]:
        raise ValueError(f"{path}: {key} exceeds the {LIMITS[key]}-unit label budget")


def _read(path, english=None, *, strict):
    entries = _entries(path)
    header, _ = next(entries, ({}, False))
    if set(header) != {"msgid", "msgstr"} or header["msgid"] != "":
        raise ValueError(f"{path}: missing gettext header")
    metadata = header["msgstr"]
    if "charset=utf-8" not in metadata.lower():
        raise ValueError(f"{path}: expected UTF-8")
    if english is not None:
        language = re.search(r"(?m)^Language:[ \t]*(\S+)[ \t]*$", metadata)
        if not language or language[1].replace("_", "-") != path.stem:
            raise ValueError(f"{path}: Language does not match filename")

    result = {}
    for fields, fuzzy in entries:
        key = fields.get("msgctxt")
        if key not in LIMITS or set(fields) != {"msgid", "msgstr", "msgctxt"}:
            raise ValueError(f"{path}: unknown or malformed context {key!r}")
        if key in result:
            raise ValueError(f"{path}: duplicate context {key}")
        source, translation = fields["msgid"], fields["msgstr"]
        if english is None:
            if not source or translation or fuzzy:
                raise ValueError(f"{path}: invalid source entry for {key}")
            result[key] = source
        elif fuzzy or not translation or source != english[key]:
            if strict:
                raise ValueError(f"{path}: {key} is fuzzy, empty or outdated")
            result[key] = english[key]
        else:
            result[key] = translation
        _validate(path, key, result[key])
    missing = LIMITS.keys() - result.keys()
    if missing and strict:
        raise ValueError(f"{path}: missing contexts {sorted(missing)}")
    return result


def load_catalog(locale, *, strict=False):
    """Return validated plain labels keyed by stable context. Incomplete drafts use English."""
    english = _read(DIRECTORY / "edui-plus.pot", strict=True)
    if locale not in LOCALES:
        if strict:
            raise ValueError(f"Unsupported locale {locale!r}")
        return english
    if locale == LOCALES[0]:
        return english
    path = DIRECTORY / f"{locale}.po"
    if not strict and not path.exists():
        return english
    return english | _read(path, english, strict=strict)


if __name__ == "__main__":
    for locale in LOCALES:
        labels = load_catalog(locale, strict=True)
        print(f"PASS {locale}: {len(labels)} native UI labels")
