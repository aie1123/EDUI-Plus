"""Exercise the read-back panels for every locale, including controller actions."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from localization import LOCALES
from panel_text import check_labels


def main():
    for locale in LOCALES:
        panel = ROOT / "build/native-package"
        if locale != "en-GB":
            panel /= locale
        nav = panel / "verified.as"
        content = panel / "verified_market_content.as"
        market = panel / "verified_market_list.as"
        check_labels(nav.read_text(encoding="utf-8"), locale, market=False)
        check_labels(content.read_text(encoding="utf-8"), locale, market=True)
        for suite, path in (("test_search.mjs", nav), ("test_market.mjs", market),
                            ("test_quantity.mjs", content)):
            subprocess.run(["node", ROOT / "tests" / suite, path], check=True, stdout=subprocess.DEVNULL)
        print(f"PASS {locale} navigation and market readback")


if __name__ == "__main__":
    main()
