"""Developer-only WARP and metadata checks in throwaway edloader roots."""
import argparse
import ctypes as c
from hashlib import sha256
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
PROBE, PLAYER = "EDUI-Probe.dll", "EDUI-Plus.dll"
LOG = Path("logs/EDUI-Probe.jsonl")
MODES = {
    "standalone": [PROBE],
    "subscriber": ["+" + PROBE, PLAYER],
    "both-active": [PROBE, PLAYER],
    "no-source": ["+" + PROBE],
    "bridge": [PROBE],
}


def warp(mode):
    module = c.WinDLL(str(Path("d3d11.dll").resolve()))
    device, level, context = c.c_void_p(), c.c_uint(), c.c_void_p()
    code = module.D3D11CreateDevice(None, 5, None, 0, None, 0, 7, c.byref(device),
                                   c.byref(level), c.byref(context))
    assert code == 0 and device.value and context.value
    if mode in ("standalone", "subscriber"):
        for _ in range(250):
            if LOG.exists() and '"name":"unsupported"' in LOG.read_text(encoding="utf-8"):
                return
            time.sleep(.01)
        raise AssertionError("Missing unsupported host verdict")


def check(mode, root):
    path = root / LOG
    player_log = root / "logs" / "EDUI-Plus.log"
    assert player_log.exists() == (PLAYER in MODES[mode])
    if player_log.exists():
        assert "device: first D3D11 device ready" in player_log.read_text(encoding="utf-8")
    if mode in ("both-active", "no-source"):
        assert not path.exists()
        return
    data = path.read_text(encoding="ascii")
    assert all(needle not in data for needle in ("private", "TextInputBegin", "EDUI-Plus.Search", str(root)))
    rows = [json.loads(line) for line in data.splitlines()]
    assert len({row["session"] for row in rows}) == 1
    assert {row["schema"] for row in rows} == {1}
    expected = "subscriber" if mode == "subscriber" else "standalone"
    assert [row["name"] for row in rows if row["kind"] == "session"] == [expected]
    if mode != "bridge":
        assert [row["name"] for row in rows if row["kind"] == "status"] == ["unsupported"]
        assert not any(row["kind"] in ("event", "panel") for row in rows)
        return
    assert [row["name"] for row in rows if row["kind"] == "locale"] == ["zh-CN"]
    events = [row for row in rows if row["kind"] == "event"]
    assert 1 <= len(events) <= 11 and events[-1]["count"] == 1024
    assert {row["name"] for row in events} == {"SelectFilters"}
    panels = [row for row in rows if row["kind"] == "panel"]
    assert {row["name"] for row in panels} == {"CockpitInternalPanel2:gfx", "TradeCargoMenu2:gfx"}
    assert {row["stage"] for row in panels} == {"observed", "replaced"}
    check_hash = sha256(b"CFX_private_fixture").hexdigest()
    assert {row["sha256"] for row in panels} == {"", check_hash}
    assert all(row["bytes"] == 0 or row["format"] == "CFX" for row in panels)


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("loader", type=Path, help="edloader DLL or game directory")
    parser.add_argument("--probe", type=Path, default=ROOT / "build/windows-release/devtools" / PROBE)
    parser.add_argument("--player", type=Path, default=ROOT / "build/release" / PLAYER)
    parser.add_argument("--bridge", type=Path, help="Also check synthetic events with test_probe_bridge.exe")
    args = parser.parse_args()
    loader = args.loader / "d3d11_edloader.dll" if args.loader.is_dir() else args.loader
    binary = args.probe.read_bytes()
    assert (ROOT / "third_party/minhook/LICENSE.txt").read_bytes() in binary
    assert all(name not in binary for name in (b"EDUI-Plus.Search.Open", b"Market.json", b"SetWindowsHookExW"))
    for mode, lines in MODES.items():
        if mode == "bridge" and not args.bridge:
            continue
        with tempfile.TemporaryDirectory(prefix="edui-probe-") as tmp:
            root = Path(tmp)
            for folder in ("config", "plugins", "logs"):
                (root / folder).mkdir()
            (root / "edloader.txt").write_text("\n".join(lines) + "\n", encoding="ascii")
            shutil.copy2(args.probe, root / "plugins" / PROBE)
            env = dict(os.environ, EDLOADER_DIR=str(root))
            for key in ("EDLOADER_CONFIG_DIR", "EDLOADER_LOG_DIR"):
                env.pop(key, None)
            if mode == "bridge":
                env.update(EDLOADER_CONFIG_DIR=str(root / "config"), EDLOADER_LOG_DIR=str(root / "logs"))
                command = [args.bridge.resolve(), root / "plugins" / PROBE]
            else:
                shutil.copy2(loader, root / "d3d11.dll")
                if PLAYER in lines:
                    shutil.copy2(args.player, root / "plugins" / PLAYER)
                command = [sys.executable, "-B", Path(__file__).resolve(), "--warp", mode]
            subprocess.run(command, cwd=root, env=env, check=True, timeout=20)
            check(mode, root)
            print(f"PASS EDUI-Probe {mode}")


if __name__ == "__main__":
    if sys.argv[1:2] == ["--warp"]:
        warp(sys.argv[2])
    else:
        run()
