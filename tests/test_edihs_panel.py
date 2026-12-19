"""Compile a local panel with an independent button. No EDIHS files are used."""
from pathlib import Path
import hashlib
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from build_panel_resource import BUILD, CLASS, PANEL, STOCK, split_abc
from compose_edihs import compose


def sample_host(source):
    # Deliberately use a local event, not a guess at the other plugin's API.
    def after(line, extra):
        nonlocal source
        if source.count(line) != 1:
            raise ValueError("Missing fixture anchor " + line)
        source = source.replace(line, line + "\n" + extra)

    after("public var systemMapbtn:Button;", """      public var partnerLabel:Label;
      public var partnerButton:Button;""")
    after("this.systemMapbtn = new Button();", """         this.partnerLabel = new Label();
         this.partnerButton = new Button();""")
    after("this.navContainer.addChild(this.systemMapbtn);", """         this.navContainer.addChild(this.partnerLabel);
         this.navContainer.addChild(this.partnerButton);""")
    after("this.systemMapbtn.width = 100;", """         this.partnerLabel.setDimensions(100,"auto");
         this.partnerButton.setDimensions(100,60);""")
    after('this.systemMapbtn.style = "locationPanelNavButtonStyle";', """         this.partnerButton.style = "locationPanelNavButtonStyle";
         this.partnerLabel.setStyle("textStyle","labelTextMinor");
         this.partnerLabel.setStyle("fontSize",18);""")
    after('this.systemMapbtn.icon = "icons.SystemIcon";', """         this.partnerButton.icon = "icons.RoutePlotIcon";
         this.partnerLabel.text = "EDIHS";
         this.partnerButton.addEventListener(ButtonEvent.SELECT,this.onPartnerSelect);""")
    after("      public var hBox:HBox;", """
      private function onPartnerSelect(param1:ButtonEvent) : void
      {
         dispatchEvent(new Event("FixturePartnerSelected"));
      }
""")
    return source


class Composition(unittest.TestCase):
    def test_compile_and_replay(self):
        stock = (BUILD / "stock.cfx").read_bytes()
        self.assertEqual(hashlib.sha256(stock).hexdigest(), STOCK)
        original = b"GFX" + stock[3:8] + zlib.decompress(stock[8:])
        before, after, trailer = split_abc(original)
        with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
            work = Path(tmp)
            movie, merged = work / "game.gfx", work / "combined.gfx"
            movie.write_bytes(original[:4] + struct.pack("<I", len(original)) + original[8:])

            def ffdec(*args):
                subprocess.run(["java", "-jar", BUILD / "ffdec/ffdec-cli.jar", "-onerror", "abort", *args],
                               check=True)

            ffdec("-selectclass", CLASS, "-export", "script", work, movie)
            panel = work / PANEL
            src = work / "scripts"
            out = work / "combined"
            with self.assertRaises(ValueError):
                compose(src, out, "partnerButton")
            self.assertFalse(out.exists())
            fixture = sample_host(panel.read_text(encoding="utf-8"))
            panel.write_text(fixture, encoding="utf-8")
            compose(src, out, "partnerButton")
            self.assertEqual(panel.read_text(encoding="utf-8"), fixture)
            with self.assertRaises(FileExistsError):
                compose(src, out, "partnerButton")
            with self.assertRaises(ValueError):
                compose(out, work / "again", "partnerButton")
            with self.assertRaises(ValueError):
                compose(src, work / "wrong", "systemMapbtn")
            ffdec("-importScript", movie, merged, out)
            movie_bytes = merged.read_bytes()
            self.assertEqual(split_abc(movie_bytes), (before, after, b""))
            packed = b"CFX" + movie_bytes[3:8] + zlib.compress(movie_bytes[8:] + trailer, 9)
            self.assertEqual(zlib.decompress(packed[8:]), movie_bytes[8:] + trailer)
            readback = work / "readback"
            merged.write_bytes(packed)
            ffdec("-selectclass", CLASS, "-export", "script", readback, merged)
            path = readback / PANEL
            code = path.read_text(encoding="utf-8")
            for token in ("this.partnerButton = new Button()", "this.searchButton = new Button()",
                          "this.partnerButton.addEventListener(ButtonEvent.SELECT,this.onPartnerSelect)",
                          'dispatchEvent(new Event("FixturePartnerSelected"))',
                          "EDUI-Plus.Search.PanelVersion", "this.onSearchButtonSelect"):
                self.assertEqual(code.count(token), 1, token)
            subprocess.run(["node", ROOT / "tests/test_search.mjs", path, "--partner"], check=True)


if __name__ == "__main__":
    unittest.main()
