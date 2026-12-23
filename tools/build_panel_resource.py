"""Rebuild the Navigation class and native editor entry points from this installation's stock cockpit CFX."""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

from panel_delta import write_delta
from localization import LOCALES
from panel_text import translate_panel, check_labels

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
STOCK = "aa06a5415d343fad25e876f7b341f20b5f5c90d357fb41ae4006b899d9196c3e"
CLASS = "components.panels.LocationPanelNew,elite.skins.InputFieldSkin"
PANEL = Path("scripts/components/panels/LocationPanelNew.as")


def checked(condition, message):
    if not condition:
        raise ValueError(message)


def split_abc(movie):
    # Keep every tag outside the ActionScript block, including Scaleform-specific tags.
    end = struct.unpack_from("<I", movie, 4)[0]
    pos = 12 + (5 + 4 * (movie[8] >> 3) + 7) // 8
    abc = []
    while pos < end:
        tag = struct.unpack_from("<H", movie, pos)[0]
        pos += 2
        size = tag & 63
        if size == 63:
            size = struct.unpack_from("<I", movie, pos)[0]
            pos += 4
        if tag >> 6 == 82:
            abc.append((pos, pos + size))
        pos += size
        if tag == 0:
            break
    checked(tag == 0 and pos == end and len(abc) == 1, "unexpected cockpit tag layout")
    start, stop = abc[0]
    return movie[8:start-4], movie[stop:end], movie[end:]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock", type=Path, default=BUILD / "stock.cfx")
    parser.add_argument("--ffdec", type=Path, default=BUILD / "ffdec/ffdec-cli.jar")
    parser.add_argument("--java", default="java")
    parser.add_argument("--locale", choices=LOCALES, default="en-GB")
    parser.add_argument("--output-dir", type=Path, default=BUILD / "native-package")
    args = parser.parse_args()
    sys.path.insert(0, str(BUILD / "ui-check-deps"))
    import zopfli.zlib

    def ffdec(*params):
        subprocess.run([args.java, "-jar", args.ffdec, "-onerror", "abort", *params], check=True)

    stock = args.stock.read_bytes()
    checked(hashlib.sha256(stock).hexdigest() == STOCK, "unreviewed stock panel")
    original = b"GFX" + stock[3:8] + zlib.decompress(stock[8:])
    before, after, trailer = split_abc(original)
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        work = Path(tmp)
        src, mod = work / "original.gfx", work / "modified.gfx"
        src.write_bytes(original[:4] + struct.pack("<I", len(original)) + original[8:])
        ffdec("-selectclass", CLASS, "-export", "script", work, src)
        subprocess.run([sys.executable, "-B", ROOT / "tools/patch_scaleform.py", work / "scripts"], check=True)
        translate_panel(work / PANEL, args.locale, market=False)
        ffdec("-importScript", src, mod, work / "scripts")
        movie = mod.read_bytes()
        checked(movie[:4] == original[:4] and split_abc(movie) == (before, after, b""),
                "unexpected non-ABC modification")
        body = movie[8:] + trailer
        cfx = b"CFX" + movie[3:8] + zopfli.zlib.compress(body, numiterations=8)
        checked(len(cfx) <= len(stock) and zlib.decompress(cfx[8:]) == body, "bad CFX or too large")
        final = work / "packed.gfx"
        final.write_bytes(cfx)
        verify = work / "verify"
        ffdec("-selectclass", CLASS, "-export", "script", verify, final)
        code = (verify / PANEL).read_text(encoding="utf-8")
        check_labels(code, args.locale, market=False)
        skin = (verify / "scripts/elite/skins/InputFieldSkin.as").read_text(encoding="utf-8")
        for token in ("beginSearchEditing", "endSearchEditing", "enterSoftKeyboardMode()", "exitSoftKeyboardMode()", "addFrameScript"):
            checked(token in skin, f"missing editor method: {token}")
        for token in ('"TextInputBegin",[this.searchInput.text,false,false]', "TextInputEnd", "guardSearchInput",
                      "EDUI-Plus.Search.OpenQuery", "EDUI-Plus.Search.Read", "EDUI-Plus.Search.Close", "EDUI-Plus.Search.ControllerUp",
                      "EDUI-Plus.Search.Applied",
                      "SetInputText", "lockFocus(this.locationContainer)", "TextEvent.TEXT_INPUT", "Keyboard.BACKSPACE",
                      "this.searchKeys = new HBox()", "key.addEventListener(ButtonEvent.SELECT,this.onSearchKeySelect)", "onSearchFrame", "this.locationContainer.addChild(this.searchKeys)", "beginSearchEditing", "navContainer.addChild(this.searchButton)", "onSearchButtonSelect",
                      "icons.Search_16px", "onSearchTextChanged", "LocationSelected", "SelectFilters",
                      "ResetFilters", "ShowGalaxyMap", "ShowSystemMap", "ShowPlanetaryMap",
                      r"replace(/^\s+|\s+$/g"):
            checked(token in code, f"missing after compilation: {token}")
        checked("EDUI-Plus.Search.Diagnostic." not in code, "obsolete search event")
        checked(code.count('SendEventToGame("TextInputBegin"') == 1, "unexpected cockpit text entry call count")
        checked(code.count("this.searchButton = new Button()") == 1, "bad button count")
        out = args.output_dir
        out.mkdir(parents=True, exist_ok=True)
        (out / "verified.as").write_text(code, encoding="utf-8")
        (out / "EDUI-Plus_cockpit.cfx").write_bytes(cfx)
        digest = hashlib.sha256(cfx).hexdigest()
        write_delta(out / "panel_delta.h", stock[:8] + original[8:], cfx[:8] + body)
        print(f"Verified CFX v{cfx[3]}, {len(cfx)}/{len(stock)} bytes, trailer {len(trailer)}, {digest}")


if __name__ == "__main__":
    main()
