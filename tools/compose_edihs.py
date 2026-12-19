"""Add SEARCH to a maintainer's editable Navigation scripts in a fresh directory.

This author-side tool never reads a .mod or modifies a game installation.
Only the two classes relevant to Navigation are produced for review.
"""
import argparse
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PANEL = Path("components/panels/LocationPanelNew.as")
SKIN = Path("elite/skins/InputFieldSkin.as")
NATIVE = {"filtersbtn", "clearbtn", "galaxyMapbtn", "systemMapbtn", "planetMapbtn",
          "jumpingCancelButton", "searchButton"}

SHARED = """      private var _hostInputBeforeSearch:Function;

      private function configureSharedSearch() : void
      {
         var supported:Boolean = UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.PanelVersion") == 1;
         this.searchButton.includeInLayoutAndVisible = supported;
         this.searchLabel.includeInLayoutAndVisible = supported;
         if(supported)
         {
            this._hostInputBeforeSearch = this.handleInputFunc;
            this.handleInputFunc = this.sharedSearchInput;
         }
      }

      private function sharedSearchInput(owner:*, event:Event, focus:IFocusElement) : Boolean
      {
         if(this.handleNativeSearchInput(owner,event,focus))
         {
            return true;
         }
         if(this._hostInputBeforeSearch != null)
         {
            return this._hostInputBeforeSearch(owner,event,focus);
         }
         return false;
      }

"""


def once(text, anchor, replacement):
    if text.count(anchor) != 1:
        raise ValueError(f"Expected one host anchor: {anchor[:76]}")
    return text.replace(anchor, replacement, 1)


def compose(scripts, output, button):
    if output.exists():
        raise FileExistsError("Use a new output directory")
    if button in NATIVE or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", button):
        raise ValueError("Supply the existing additional button's AS3 field name")
    original = (scripts / PANEL).read_text(encoding="utf-8")
    skin = (scripts / SKIN).read_text(encoding="utf-8")
    if any(s in original for s in ("this.searchButton", "function hide(", "configureSharedSearch",
                                   "_hostInputBeforeSearch", "EDUI-Plus.Search.")):
        raise ValueError("Existing search, custom hide or input field requires manual review")
    if "beginSearchEditing" in skin or "endSearchEditing" in skin:
        raise ValueError("Custom editor requires manual review")
    nav = re.findall(r"this\.navContainer\.addChild\(this\.(\w+)\);", original)
    if nav.count(button) != 1 or "systemMapbtn" not in nav or nav.index(button) <= nav.index("systemMapbtn"):
        raise ValueError("Expected one additional button below System Map")
    bindings = re.findall(rf"this\.{button}\.addEventListener\(ButtonEvent\.SELECT,this\.(\w+)\);", original)
    if len(bindings) != 1:
        raise ValueError("Expected a single bound SELECT callback")
    handler = bindings[0]
    if original.count(f"ButtonEvent.SELECT,this.{handler}") != 1:
        raise ValueError("The partner handler is shared with another control")
    method = re.findall(rf"      private function {handler}\(\w+:ButtonEvent\) : void\n      \{{", original)
    if len(method) != 1:
        raise ValueError("Expected a private ButtonEvent handler")
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        for path, text in ((PANEL, original), (SKIN, skin)):
            (work / path).parent.mkdir(parents=True, exist_ok=True)
            (work / path).write_text(text, encoding="utf-8")
        subprocess.run([sys.executable, "-B", ROOT / "tools/patch_scaleform.py", work], check=True)
        panel = (work / PANEL).read_text(encoding="utf-8")
        editor = (work / SKIN).read_text(encoding="utf-8")

    # Keep the host action, close only EDUI's edit state before its existing handler.
    panel = once(panel, method[0], method[0] + "\n         this.closeSearch(false);")
    panel = once(panel, "         this.handleInputFunc = this.handleNativeSearchInput;\n", "")
    # Bind after all partner initialization, preserving any existing input handler.
    init = re.findall(r"      override protected function init\(\) : void\n      \{\n.*?\n      \}", panel, re.S)
    if len(init) != 1:
        raise ValueError("Cannot identify Navigation initialization")
    panel = once(panel, init[0], SHARED + init[0].removesuffix("      }") +
                 "         this.configureSharedSearch();\n      }")
    order = re.findall(r"this\.navContainer\.addChild\(this\.(\w+)\);", panel)
    index = nav.index("clearbtn") + 1
    if order != nav[:index] + ["searchLabel", "searchButton"] + nav[index:]:
        raise ValueError("Existing Navigation order changed")
    # No overwriting the source tree, even when validation or compilation fails.
    output.mkdir(parents=True, exist_ok=False)
    for path, text in ((PANEL, panel), (SKIN, editor)):
        (output / path).parent.mkdir(parents=True, exist_ok=True)
        (output / path).write_text(text, encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scripts", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--button", required=True, help="Existing companion Button field in LocationPanelNew")
    args = parser.parse_args()
    compose(args.scripts, args.output, args.button)
