"""Check the exact files staged by cmake --install before making a release."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import sys
import zlib

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "tools"))
from localization import LOCALES
build = root / "build"
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--stage", type=Path, default=build / "release")
parser.add_argument("--market-stock", type=Path)
parser.add_argument("--radio-stock", type=Path, default=build / "references/radio-stock/stock.cfx")
args = parser.parse_args()
stage = args.stage
name = "EDUI-Plus.dll"
files = [p.name for p in stage.iterdir()]
if files != [name] or not (stage / name).is_file():
    raise SystemExit(f"Expected only {name} in {stage}, found {files}")
dll = (stage / name).read_bytes()
if dll != (build / "windows-release/Release" / name).read_bytes():
    raise SystemExit("Staged DLL differs from the Release build")
version = re.search(r'project\("EDUI-Plus" VERSION ([0-9.]+)', (root / "CMakeLists.txt").read_text())[1]
for field in (name, version, "EDUI-Plus requires edloader"):
    if field.encode("utf-16le") not in dll:
        raise SystemExit(f"Missing DLL metadata or runtime message: {field}")
for notice in (root / "third_party/minhook/LICENSE.txt", build / "windows-release/_deps/libdeflate-src/COPYING",
               build / "windows-release/_deps/yyjson-src/LICENSE"):
    text = notice.read_bytes()
    if not text or text not in dll:
        raise SystemExit(f"Missing embedded notice: {notice.name}")
panels = [build / "stock.cfx", args.radio_stock]
if args.market_stock:
    panels.append(args.market_stock)
for tag in LOCALES:
    directory = build / "native-package"
    if tag != "en-GB":
        directory /= tag
    for panel in ("cockpit", "market", "radio"):
        movie = (build / "native-package/locales" / tag / "radio/_radio.cfx" if panel == "radio"
                 else directory / f"EDUI-Plus_{panel}.cfx")
        panels.append(movie)
        packed = movie.read_bytes()
        target_hash = sha256(packed[:8] + zlib.decompress(packed[8:])).hexdigest()
        if target_hash.encode("ascii") not in dll:
            raise SystemExit(f"Missing {tag} {panel} recipe")
for path in panels:
    movie = path.read_bytes()
    if movie in dll or zlib.decompress(movie[8:]) in dll:
        raise SystemExit(f"Full panel embedded: {path.name}")
print(f"PASS {name} {version}, single file, notices present, no full reference panels")
print(f"{len(dll):,} bytes, SHA-256 {sha256(dll).hexdigest()}")
