"""Summarize a same-launch pair of EDUI-Plus and EDModHost logs without printing player data."""
import argparse
from datetime import datetime
import json
from pathlib import Path
import re

BOOT = re.compile(r"^\[(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d+)\] EDUI-Plus [0-9.]+:", re.M)


def observe(plugin, host, *, host_modified=None):
    boot = list(BOOT.finditer(plugin))
    if not boot:
        raise ValueError("Missing EDUI-Plus launch marker")
    last = boot[-1]
    start = datetime.fromisoformat(last[1])
    if host_modified is not None and host_modified < start.timestamp() - 30:
        raise ValueError("Host log predates the current EDUI-Plus launch")
    current = plugin[last.start():]
    # EDModHost resets its file on launch, whereas EDUI-Plus appends.
    host = host.rsplit("[EDModHost] Log started", 1)[-1]
    edihs = [line for line in host.splitlines() if "[edihs]" in line.lower()]
    if not edihs:
        raise ValueError("No EDIHS activity in the host log")

    def served(panel):
        return any(f"OpenFile({panel}) -> SERVED_VIRTUAL" in line for line in edihs)

    nav = "no lookup observed"
    if "resource: CockpitExternalPanel:gfx requested" in current:
        nav = "lookup observed"
    if "resource: CockpitExternalPanel:gfx skipped" in current:
        nav = "skipped"
    if "resource: replaced CockpitExternalPanel:gfx" in current:
        nav = "replacement observed"
    return {
        "navigation": nav,
        "market": "resource: replaced TradeCargoMenu2:gfx" in current,
        "edihs_panel_1": served("CockpitExternalPanel"),
        "edihs_panel_4": served("CockpitInternalPanel2"),
        "edihs_hotkey": any("[Hotkey] Opening standalone" in line for line in edihs),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("plugin_log", type=Path)
    parser.add_argument("host_log", type=Path)
    args = parser.parse_args()
    try:
        report = observe(args.plugin_log.read_text(encoding="utf-8-sig", errors="replace"),
                         args.host_log.read_text(encoding="utf-8-sig", errors="replace"),
                         host_modified=args.host_log.stat().st_mtime)
    except OSError:
        parser.error("Could not read both log files")
    except ValueError as error:
        parser.error(str(error))
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
