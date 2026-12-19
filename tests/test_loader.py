"""Isolated Windows WARP smoke test. Run in a fresh process for each case."""
import argparse
import ctypes as c
import os
from pathlib import Path
import shutil
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("loader", type=Path, help="Path to edloader's DLL, or a game folder with d3d11_edloader.dll")
parser.add_argument("--stage", type=Path, help="Directory containing the staged plugin to exercise")
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--disabled", action="store_true")
mode.add_argument("--without-loader", action="store_true")
mode.add_argument("--compatible", action="store_true", help="Check a development INI with explicit auto")
mode.add_argument("--old-ini", action="store_true", help="A stale development setting must not block automatic checks")
args = parser.parse_args()

build = Path(__file__).resolve().parents[1] / "build"
release = args.stage or build / "release"
runs = build / "test-runs" / "loader"
runs.mkdir(parents=True, exist_ok=True)
root = Path(tempfile.mkdtemp(prefix="edui-plus-loader-", dir=runs))
print(root, flush=True)
for sub in ("plugins", "config", "logs"):
    (root / sub).mkdir()
for key in ("EDLOADER_DIR", "EDLOADER_CONFIG_DIR", "EDLOADER_LOG_DIR"):
    os.environ.pop(key, None)
name = "EDUI-Plus.dll"
shutil.copy2(release / name, root / "plugins" / name)
assert list((root / "plugins").iterdir()) == [root / "plugins" / name]
(root / "edloader.txt").write_text("EDUI-Plus.dll\n", encoding="ascii")
if args.disabled:
    (root / "config/EDUI-Plus.ini").write_text("[EDUI-Plus]\nenabled=0\n")
if args.compatible:
    (root / "config/EDUI-Plus.ini").write_text("[EDUI-Plus]\ncompatibility=auto\n")
if args.old_ini:
    (root / "config/EDUI-Plus.ini").write_text("[EDUI-Plus]\ncompatibility=strict\n")
if args.without_loader:
    module = root / "plugins" / name
else:
    os.environ["EDLOADER_DIR"] = str(root)
    module = root / "d3d11.dll"
    source = args.loader / "d3d11_edloader.dll" if args.loader.is_dir() else args.loader
    shutil.copy2(source, module)
os.chdir(root)
loader = c.WinDLL(str(module))
device, level, context = c.c_void_p(), c.c_uint(), c.c_void_p()
hr = loader.D3D11CreateDevice(None, 5, None, 0, None, 0, 7, c.byref(device), c.byref(level), c.byref(context))
print("WARP", hex(hr), hex(level.value), flush=True)
assert hr == 0 and device.value and context.value
assert loader.D3D11CreateDeviceAndSwapChain
if args.without_loader:
    log = (root / "plugins/EDUI-Plus.log").read_text(encoding="utf-8")
    print(log)
    assert "EDUI-Plus requires edloader, forwarding only" in log
    assert "resource:" not in log and "search:" not in log
    raise SystemExit(0)
chain = (root / "logs/edloader.log").read_text(encoding="utf-8")
print([line for line in chain.splitlines() if "chain[" in line or "EDUI-Plus" in line])
log = (root / "logs/EDUI-Plus.log").read_text(encoding="utf-8")
print(log)
assert "chain[0] = edui-plus.dll" in chain.lower()
assert "device: first D3D11 device ready" in log
if args.disabled:
    assert "config: disabled" in log and "resource:" not in log
else:
    assert "compatibility mode: auto" in log and "expected Elite Dangerous Odyssey 4.5 client" in log
    assert "search:" not in log
