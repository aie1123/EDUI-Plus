"""Check the exact files staged by cmake --install before making a release."""
from hashlib import sha256
from pathlib import Path
import re
import zlib

root = Path(__file__).resolve().parents[1]
build = root / "build"
stage = build / "release"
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
for notice in (root / "third_party/minhook/LICENSE.txt", build / "windows-release/_deps/libdeflate-src/COPYING"):
    text = notice.read_bytes()
    if not text or text not in dll:
        raise SystemExit(f"Missing embedded notice: {notice.name}")
for path in (build / "stock.cfx", build / "native-package/EDUI-Plus_cockpit.cfx"):
    movie = path.read_bytes()
    if movie in dll or zlib.decompress(movie[8:]) in dll:
        raise SystemExit(f"Full panel embedded: {path.name}")
print(f"PASS {name} {version}, single file, notices present, no full reference panels")
print(f"{len(dll):,} bytes, SHA-256 {sha256(dll).hexdigest()}")
