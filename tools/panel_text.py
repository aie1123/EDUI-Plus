"""Apply a catalog only to EDUI-Plus controls, never to stock labels or actions."""
from localization import load_catalog


def panel_labels(locale, market):
    labels = load_catalog(locale, strict=True)
    keys = ",".join('"' + labels[k] + '"' for k in ("space", "del", "next", "results", "back"))
    result = [f'labels.push({keys});']
    if market:
        result.extend([
            f'<Label id="searchButtonLabel" text="{labels["search"]}"',
            f'this.searchButtonLabel.text = "{labels["search"]}";',
            f'this.searchButtonLabel.text = "{labels["clear_search"]}";',
            f'this.searchInput.defaultText = "{labels["commodities"]}";',
        ])
    else:
        result.extend([
            f'this.searchLabel.text = "{labels["search"]}";',
            f'this.searchInput.defaultText = "{labels["locations"]}";',
        ])
    return result


def translate_panel(path, locale, *, market):
    code = path.read_text(encoding="utf-8")
    for anchor, translated in zip(panel_labels("en-GB", market), panel_labels(locale, market), strict=True):
        if code.count(anchor) != 1:
            raise ValueError(f"Ambiguous or missing text in {path.name}: {anchor}")
        code = code.replace(anchor, translated, 1)
    path.write_text(code, encoding="utf-8")


def check_labels(code, locale, *, market):
    for label in panel_labels(locale, market):
        if code.count(label) != 1:
            raise ValueError(f"{locale} label did not survive FFDec round-trip: {label!a}")
