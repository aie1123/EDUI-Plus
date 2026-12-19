"""Summarize the last Probe session and compare observed panel versions locally."""
import argparse
from collections import deque
import json
from pathlib import Path
import re


def sessions(lines):
    recent = deque(maxlen=2)
    for line in lines:
        try:
            row = json.loads(line)
        except ValueError:
            continue  # The writer may still be appending the last line.
        if not isinstance(row, dict) or row.get("schema") != 1:
            continue
        session, name, kind = row.get("session"), row.get("name"), row.get("kind")
        if not isinstance(session, str) or not session.isdigit() or not isinstance(name, str):
            continue
        if kind == "session" and name in ("subscriber", "standalone"):
            recent.append({"id": session, "mode": name, "panels": {}, "locale": None, "status": None})
        if not recent or session != recent[-1]["id"]:
            continue
        current = recent[-1]
        if kind == "status" and name in ("unsupported", "ready"):
            current["status"] = name
        if kind == "locale" and re.fullmatch(r"[a-z]{2}-[A-Z]{2}", name):
            current["locale"] = name
        if kind != "panel" or not re.fullmatch(r"[\w-]{1,91}:gfx", name, re.ASCII | re.I):
            continue
        stage, digest = row.get("stage"), row.get("sha256")
        if stage not in ("observed", "replaced") or not isinstance(digest, str):
            continue
        hashes = current["panels"].setdefault((name, stage), set())
        if re.fullmatch(r"[0-9a-f]{64}", digest):
            hashes.add(digest)
    return recent


def summarize(recent):
    if not recent:
        return {"sessions": 0}
    latest = recent[-1]
    now = latest["panels"]
    report = {"sessions": len(recent), "mode": latest["mode"], "status": latest["status"],
              "language": latest["locale"], "observed": sorted(k for k, s in now if s == "observed"),
              "replaced": sorted(k for k, s in now if s == "replaced")}
    if len(recent) == 2:
        old = recent[0]["panels"]
        # Repeated lookups may return the already-replaced panel. Exclude that
        # digest when comparing the original resources across language changes.
        def original(data, name):
            return data.get((name, "observed"), set()) - data.get((name, "replaced"), set())

        before = {k for k, s in old if s == "observed"}
        after = set(report["observed"])
        report["only_this_session"] = sorted(after - before)
        report["only_previous_session"] = sorted(before - after)
        report["changed_originals"] = []
        report["insufficient_evidence"] = []
        for name in sorted(before & after):
            first, second = original(old, name), original(now, name)
            if len(first) != 1 or len(second) != 1:
                report["insufficient_evidence"].append(name)
            elif first != second:
                report["changed_originals"].append(name)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path, nargs="?", default=Path.home() / "edloader/logs/EDUI-Probe.jsonl")
    args = parser.parse_args()
    try:
        with args.log.open(encoding="utf-8-sig", errors="replace") as file:
            print(json.dumps(summarize(sessions(file)), indent=2))
    except OSError:
        parser.error("Cannot read EDUI-Probe.jsonl. Supply a local Probe log path.")
