"""Build a local market movie delta for the reviewed Odyssey 4.5.0.1 resource."""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

from build_panel_resource import BUILD, checked, split_abc
from panel_delta import write_delta
from patch_market import CONTENT, MARKET, SKIN, patch_scripts
from localization import LOCALES
from panel_text import translate_panel, check_labels

STOCK = "c372fbb12cf9cc63e9721af65366cceced1adfd9d91cdab1bd2abced05e4c088"
CLASSES = "components.Content,components.MarketItemsContainer,elite.skins.InputFieldSkin"
# Read back the untouched native callbacks as well. Never reimport these classes.
REPLAY = {
    "input": "core.input.InputManager",
    "stepper": "core.components.NumericStepper",
    "carrier": "components.FleetCarrierBuySellData",
    "popup": "components.BuySellPopup",
    "comm": "comm.GameComm",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, default=BUILD / "native-package")
    parser.add_argument("--ffdec", type=Path, default=BUILD / "ffdec/ffdec-cli.jar")
    parser.add_argument("--java", default="java")
    parser.add_argument("--locale", choices=LOCALES, default="en-GB")
    args = parser.parse_args()
    sys.path.insert(0, str(BUILD / "ui-check-deps"))
    import zopfli.zlib

    def ffdec(*params):
        subprocess.run([args.java, "-jar", args.ffdec, "-onerror", "abort", *params], check=True)

    stock = args.stock.read_bytes()
    checked(hashlib.sha256(stock).hexdigest() == STOCK, "unreviewed stock market")
    original = b"GFX" + stock[3:8] + zlib.decompress(stock[8:])
    before, after, trailer = split_abc(original)
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        work = Path(tmp)
        src, mod = work / "original.gfx", work / "modified.gfx"
        src.write_bytes(original[:4] + struct.pack("<I", len(original)) + original[8:])
        ffdec("-selectclass", CLASSES, "-export", "script", work, src)
        patch_scripts(work / "scripts")
        translate_panel(work / "scripts" / CONTENT, args.locale, market=True)
        ffdec("-importScript", src, mod, work / "scripts")
        movie = mod.read_bytes()
        checked(movie[:4] == original[:4] and split_abc(movie) == (before, after, b""),
                "unexpected non-ABC market modification")
        body = movie[8:] + trailer
        # The market contains both assets and script data with distinct compression
        # characteristics. Let Zopfli choose more than its default 15 blocks.
        cfx = b"CFX" + movie[3:8] + zopfli.zlib.compress(body, numiterations=8, blocksplittingmax=0)
        checked(len(cfx) <= len(stock) and zlib.decompress(cfx[8:]) == body,
                f"bad market CFX or too large ({len(cfx)}/{len(stock)})")
        final = work / "packed.gfx"
        final.write_bytes(cfx)
        verify = work / "verify"
        ffdec("-selectclass", ",".join([CLASSES, *REPLAY.values()]), "-export", "script", verify, final)
        content = (verify / "scripts" / CONTENT).read_text(encoding="utf-8")
        check_labels(content, args.locale, market=True)
        market = (verify / "scripts" / MARKET).read_text(encoding="utf-8")
        skin = (verify / "scripts" / SKIN).read_text(encoding="utf-8")
        for token in ("id=\"searchButton\"", "icons.Search_16px", "onSearchButtonSelect",
                      "TextInputBegin", "EDUI-Plus.Search.OpenQuery", "EDUI-Plus.Search.Read",
                      "EDUI-Plus.Search.MarketRefresh", "purpleButtonStyle",
                      "trade.stockStepper", "trade.buySellButton", "this.quantityStep.current = amount",
                      "this.guardQuantityConfirm", "this.quantityFrame", "this.validQuantity()", "this.focusQuantity();",
                      'StyleManager.instance.setStyle(MarketItem,"waitForSelectAnimation",false)',
                      'StyleManager.instance.setStyle(ManagementItem,"waitForSelectAnimation",false)',
                      "carrier.buySellPriceStepper", "carrier.minMaxStockStepper", "this.cancelCarrierQuantity",
                      "this.buySellPopup.infoBtn", "RadioButtonEvent.CHANGED", "this.carrierOrder.buyData",
                      "this.carrierOrder.sellData", "this.searchButtonLabel.includeInLayoutAndVisible = !this._isBartender",
                      "MarketStates.MARKET_STATE_BUYFROM", "MarketStates.MARKET_STATE_SELLTO"):
            checked(token in content, f"missing market control after compilation: {token}")
        for token in ("this._buyDataProvider", "this._sellDataProvider", "EDUI-Plus.Search.MarketMatch.",
                      "MarketStates.MARKET_STATE_MANAGE", "UIModes.UI_MODE_MANAGE_CARRIER",
                      "this.bindMarketSearch(_loc1_)", "onMarketItemSelect(this._state,_loc2_.id)"):
            checked(token in market, f"missing market list behavior after compilation: {token}")
        for token in ("beginSearchEditing", "endSearchEditing", "addFrameScript"):
            checked(token in skin, f"missing market editor method: {token}")
        out = args.output_dir
        out.mkdir(parents=True, exist_ok=True)
        (out / "EDUI-Plus_market.cfx").write_bytes(cfx)
        (out / "verified_market_content.as").write_text(content, encoding="utf-8")
        (out / "verified_market_list.as").write_text(market, encoding="utf-8")
        for name, class_name in REPLAY.items():
            script = verify / "scripts" / (class_name.replace(".", "/") + ".as")
            (out / f"verified_market_{name}.as").write_text(script.read_text(encoding="utf-8"), encoding="utf-8")
        write_delta(out / "market_delta.h", stock[:8] + original[8:], cfx[:8] + body)
        print(f"Verified market CFX v{cfx[3]}, {len(cfx)}/{len(stock)} bytes, trailer {len(trailer)}")


if __name__ == "__main__":
    main()
