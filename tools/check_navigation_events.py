"""Check how Odyssey groups its existing navigation events, using only the file on disk."""
import bisect
import argparse
import hashlib
from pathlib import Path
import re
import struct
import sys

# Compare independent controls. An event name alone cannot identify a panel.
GROUPS = {
    "external": ("ExternalOnPanel", "LocationSelected", "ExternalOnPopup",
                 "ExternalPopupRowSelected", "ShowGalaxyMap", "ShowSystemMap",
                 "SelectFilters", "ResetFilters", "OnFocusOnContactsList"),
    "access": ("OnCloseAccessUI", "OnNavigationFilterButtonSelected",
               "OnNavigationClearFiltersSelected", "OnShuttleShortRangeSelected",
               "OnShowGalaxyMapBtnSelected", "OnShowSystemMapBtnSelected"),
    "internal": ("InternalOnPanel", "SetFilterButton", "CargoSelected",
                 "MaterialSelected", "ModuleGroupSelected"),
}
# A candidate x64 RIP-relative LEA. Only count references to exact, bounded
# UI names within a single x64 unwind record. No build-specific addresses.
NAME_REF = re.compile(rb"[\x48-\x4f]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d]")


def navigation_groups(data, *, bindings=False):
    pe = struct.unpack_from("<I", data, 60)[0]
    if data[:2] != b"MZ" or data[pe:pe + 6] != b"PE\0\0\x64\x86":
        raise ValueError("Expected a Windows x64 game image")
    section_count = struct.unpack_from("<H", data, pe + 6)[0]
    optional_size = struct.unpack_from("<H", data, pe + 20)[0]
    optional = pe + 24
    if struct.unpack_from("<H", data, optional)[0] != 0x20B or optional_size < 144:
        raise ValueError("Missing PE32+ metadata")
    sections = {}
    for i in range(section_count):
        name, _, rva, size, offset = struct.unpack_from("<8sIIII", data, optional + optional_size + 40 * i)
        if offset + size > len(data):
            raise ValueError("Truncated image")
        sections[name.rstrip(b"\0")] = (rva, size, offset)
    start, length, offset = sections[b".text"]
    directory, size = struct.unpack_from("<II", data, optional + 112 + 3 * 8)
    records = []
    for rva, length_on_disk, raw in sections.values():
        if rva <= directory and directory + size <= rva + length_on_disk:
            pos = raw + directory - rva
            records = list(struct.iter_unpack("<III", data[pos:pos + size]))
            break
    if not records or records != sorted(records):
        raise ValueError("Missing or unordered function ranges")

    literals = {}
    checks = list(GROUPS.values())
    if bindings:
        checks.append(("SetDestinationData", "destinationList", "filtersActive", "routeProgress"))
    for names in checks:
        for name in names:
            needle = b"\0" + name.encode("ascii") + b"\0"
            at = data.find(needle) + 1
            if not at or data.find(needle, at) != -1:
                raise ValueError(f"Missing or ambiguous name {name}")
            for rva, disk_size, raw in sections.values():
                if raw <= at < raw + disk_size:
                    literals[rva + at - raw] = name
                    break

    uses = {name: [] for names in checks for name in names}
    for match in NAME_REF.finditer(data, offset, offset + length):
        pos = match.start()
        here = start + pos - offset
        target = here + 7 + struct.unpack_from("<i", data, pos + 3)[0]
        if target not in literals:
            continue
        index = bisect.bisect_right(records, (here, 1 << 32)) - 1
        if index >= 0 and here + 7 <= records[index][1]:
            uses[literals[target]].append(index)

    owners = {}
    for group, names in GROUPS.items():
        records_used = {i for name in names for i in uses[name]}
        if len(records_used) != 1 or any(len(uses[name]) != 2 for name in names):
            raise ValueError(f"Review changed UI event references in {group}")
        if records_used.intersection(owners.values()):
            raise ValueError("Previously distinct panel event groups overlap")
        owners[group] = records_used.pop()
    if bindings:
        from navigation_bindings import check_bindings
        check_bindings(data, sections, records, owners, uses, GROUPS)
    return GROUPS


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("--bindings", action="store_true", help="Check callback and destination metadata with Capstone")
    args = parser.parse_args()
    if args.game.name.lower() != "elitedangerous64.exe":
        parser.error("Expected EliteDangerous64.exe")
    try:
        image = args.game.read_bytes()
        print("SHA256", hashlib.sha256(image).hexdigest())
        for name, events in navigation_groups(image, bindings=args.bindings).items():
            print(name, ", ".join(events))
        print("Three distinct event groups confirmed. Native control creation remains unverified.")
    except (OSError, ValueError, KeyError, struct.error, ImportError) as error:
        sys.exit(f"Inconclusive. {error}")
