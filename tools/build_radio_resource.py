"""Rebuild and verify the two radio classes in the reviewed cockpit internal panel."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import zlib

from build_panel_resource import BUILD, checked, split_abc
from localization import LOCALES
from panel_delta import write_delta
from radio_mode_icons import ICONS
from radio_text import radio_labels

STOCK = "9f5742ce1c4e8ed517ae03429736d483464f294d0dca3dada165953efe4f299c"
STOCK_SIZE = 581675
HOME = Path("components/audio/AudioPlayer.as")
PLAYLIST = Path("components/panels/AudioPanel.as")
CLASSES = "components.audio.AudioPlayer,components.panels.AudioPanel"
VERIFY_CLASSES = ",".join([CLASSES, *("eduiplus.radio." + name for name in ICONS)])
OUTPUT = BUILD / "native-package" / "locales"


def reviewed_movie(stock):
    checked(len(stock) == STOCK_SIZE and hashlib.sha256(stock).hexdigest() == STOCK,
            "unreviewed CockpitInternalPanel2:gfx")
    return b"GFX" + stock[3:8] + zlib.decompress(stock[8:])


def pack_movie(movie, original, compress):
    before, after, trailer = split_abc(original)
    # FFDec receives an expanded header length to keep the whole script block.
    # Its rewrite removes the post-End bytes. Restore them outside the tag stream.
    checked(movie[:4] == original[:4] and split_abc(movie) == (before, after, b""),
            "unexpected non-ABC modification to CockpitInternalPanel2")
    body = movie[8:] + trailer
    packed = b"CFX" + movie[3:8] + compress(body)
    checked(len(packed) <= STOCK_SIZE, f"radio CFX exceeds capacity ({len(packed)}/{STOCK_SIZE})")
    checked(zlib.decompress(packed[8:]) == body, "radio CFX round-trip failed")
    return packed, packed[:8] + body


def verify_scripts(home, playlist, labels):
    common = ("EDUI-Plus.Radio.", "GetGenericParam(", "private function radioFrame(",
              "AudioPlayerData.EVENT_PLAY_PAUSE_TOGGLE", "AudioPlayerData.EVENT_ON_PREVIOUS",
              "AudioPlayerData.EVENT_ON_NEXT", "TimeDisplayUtil.GetTimeLeftString")
    for token in (*common, "private function radioTitle(", '"Now."', 'this.radioAction("Toggle")',
                  'this.radioAction("Prev")', 'this.radioAction("Next")', labels["live"], labels["connecting"]):
        checked(token in home, f"missing home player behavior after compilation: {token!a}")
    for token in (*common, "radioMenu", "radioSourceSelect", "radioPick", "radioTransport",
                  "AudioPlayerData.EVENT_CLEAR_PLAYLIST", "AudioPlayerData.EVENT_TOGGLE_AUTO_REMOVE",
                  "AudioPlayerData.PLAYLIST_CONTEXT", labels["network"], labels["local"], labels["empty_local"],
                  "addIgnore(this.emptyLabel)", "addIgnore(this.radioAutoRow)", "radioLocalAction",
                  '"Restart"', '"NextMode"', '"ToggleResume"', labels["restart"], labels["resume"],
                  labels["playback"], labels["mode"], labels["on_foot"], '"ToggleOnFoot"', '"PlayOnFoot"',
                  "addIgnore(this.radioOnFootRow)", labels["sequential"], labels["shuffle"],
                  labels["repeat_all"], labels["repeat_one"]):
        checked(token in playlist, f"missing playlist behavior after compilation: {token!a}")
    for code in (home, playlist):
        for control in ("prevBtn", "playBtn", "nextBtn"):
            checked(code.count(f'id="{control}"') == 1, f"missing or duplicate native {control}")


def verify_mode_icons(scripts, playlist):
    # Asset.linkage looks up each Sprite by name at runtime. Verify the actual
    # compiled definitions as well as the four strings used by the button.
    for name, paths in ICONS.items():
        symbol = (scripts / "eduiplus/radio" / (name + ".as")).read_text(encoding="utf-8")
        checked(f'"eduiplus.radio.{name}"' in playlist and
                f"public class {name} extends Sprite" in symbol, f"invalid mode icon linkage: {name}")
        points = re.findall(r"graphics\.(moveTo|lineTo)\(([\d.]+),([\d.]+)\)", symbol)
        expected = [("lineTo" if i else "moveTo", x, y) for path in paths for i, (x, y) in enumerate(path)]
        checked([(op, float(x), float(y)) for op, x, y in points] == expected and
                symbol.count("graphics.endFill()") == len(paths), f"altered mode icon: {name}")


def generate(args, locales):
    from patch_radio_home import patch_home
    from patch_radio_playlist import patch_playlist

    sys.path.insert(0, str(BUILD / "ui-check-deps"))
    import zopfli.zlib

    def ffdec(*params):
        command = [args.java, "-jar", args.ffdec, "-onerror", "abort", *params]
        result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if result.returncode:
            sys.stderr.buffer.write(result.stdout)
            result.check_returncode()

    stock = args.stock.read_bytes()
    original = reviewed_movie(stock)
    catalogs = {locale: radio_labels(locale) for locale in locales}
    # Sharing the immutable original export keeps each locale's import isolated.
    args.output_dir.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.output_dir, prefix="radio-") as tmp:
        root = Path(tmp)
        source = root / "original.gfx"
        source.write_bytes(original[:4] + struct.pack("<I", len(original)) + original[8:])
        ffdec("-selectclass", CLASSES, "-export", "script", root, source)
        originals = {path: (root / "scripts" / path).read_text(encoding="utf-8") for path in (HOME, PLAYLIST)}

        def build(locale):
            work = root / locale
            labels = catalogs[locale]
            for path, patch in ((HOME, patch_home), (PLAYLIST, patch_playlist)):
                script = work / "scripts" / path
                script.parent.mkdir(parents=True, exist_ok=True)
                script.write_text(patch(originals[path], labels), encoding="utf-8")
            modified = work / "modified.gfx"
            ffdec("-importScript", source, modified, work / "scripts")
            packed, target = pack_movie(modified.read_bytes(), original,
                                        lambda data: zopfli.zlib.compress(data, numiterations=8))
            final = work / "packed.gfx"
            final.write_bytes(packed)
            verify = work / "verify"
            ffdec("-selectclass", VERIFY_CLASSES, "-export", "script", verify, final)
            home, playlist = ((verify / "scripts" / path).read_text(encoding="utf-8")
                              for path in (HOME, PLAYLIST))
            verify_scripts(home, playlist, labels)
            verify_mode_icons(verify / "scripts", playlist)
            out = work / "radio"
            out.mkdir()
            (out / "_radio.cfx").write_bytes(packed)
            (out / "verified_home.as").write_text(home, encoding="utf-8")
            (out / "verified_playlist.as").write_text(playlist, encoding="utf-8")
            # The consuming C++ include supplies the Segment type and locale namespace.
            write_delta(out / "radio_delta.h", stock[:8] + original[8:], target)
            print(f"{locale} verified CFX v{packed[3]}, {len(packed)}/{len(stock)} bytes, "
                  f"trailer {len(split_abc(original)[2])}", flush=True)

        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            jobs = {locale: pool.submit(build, locale) for locale in catalogs}
            for locale, job in jobs.items():
                try:
                    job.result()
                except Exception as e:
                    raise RuntimeError(f"{locale} radio build failed") from e

        # Avoid mixing partially compiled locales with a previously tested package.
        for locale in catalogs:
            dest = args.output_dir / locale / "radio"
            dest.mkdir(parents=True, exist_ok=True)
            for name in ("_radio.cfx", "verified_home.as", "verified_playlist.as", "radio_delta.h"):
                (root / locale / "radio" / name).replace(dest / name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock", type=Path, default=BUILD / "references/radio-stock/stock.cfx")
    parser.add_argument("--output-dir", type=Path, default=OUTPUT, help="Root for <locale>/radio/ outputs")
    parser.add_argument("--ffdec", type=Path, default=BUILD / "ffdec/ffdec-cli.jar")
    parser.add_argument("--java", default="java")
    parser.add_argument("--jobs", type=int, choices=range(1, 9), default=3)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--locale", choices=LOCALES, default="en-GB")
    group.add_argument("--all", action="store_true")
    args = parser.parse_args()
    generate(args, LOCALES if args.all else (args.locale,))


if __name__ == "__main__":
    main()
