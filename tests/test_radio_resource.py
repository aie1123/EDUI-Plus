"""Check the private radio builder's size and tag guards with synthetic data."""
from pathlib import Path
import struct
import sys
import unittest
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from build_radio_resource import STOCK_SIZE, pack_movie, reviewed_movie
from radio_mode_icons import ICONS


def movie(script=b"abc", trailer=b"", flags=b"flag"):
    # Minimal rectangle, frame header, one non-ABC tag, DoABC and End.
    body = (bytes(5) + struct.pack("<H", (69 << 6) | 4) + flags +
            struct.pack("<HI", (82 << 6) | 63, len(script)) + script + bytes(2))
    return b"GFX\x16" + struct.pack("<I", 8 + len(body)) + body + trailer


class RadioResourceTests(unittest.TestCase):
    def test_mode_icons_center_on_native_asset_origin(self):
        # Asset centers by height without subtracting the shape's top inset.
        for name, paths in ICONS.items():
            with self.subTest(icon=name):
                ys = [y for path in paths for _, y in path]
                self.assertEqual(min(ys), 0)

    def test_unreviewed_stock(self):
        for unreviewed in (b"", bytes(STOCK_SIZE)):
            with self.assertRaisesRegex(ValueError, "unreviewed"):
                reviewed_movie(unreviewed)

    def test_keeps_exact_trailer_outside_declared_movie(self):
        trailer = b"https\x00opaque\xff"
        changed = movie(b"longer script")
        packed, raw = pack_movie(changed, movie(trailer=trailer), zlib.compress)
        self.assertEqual(raw, b"CFX" + changed[3:] + trailer)
        self.assertEqual(struct.unpack_from("<I", raw, 4)[0], len(changed))
        self.assertEqual(packed[:8] + zlib.decompress(packed[8:]), raw)

    def test_reject_non_script_changes(self):
        for altered in (movie(flags=b"nope"), movie(trailer=b"duplicate"), b"GFX\x17" + movie()[4:]):
            with self.assertRaisesRegex(ValueError, "non-ABC"):
                pack_movie(altered, movie(), zlib.compress)

    def test_reject_overflow_and_bad_repack(self):
        with self.assertRaisesRegex(ValueError, "capacity"):
            pack_movie(movie(), movie(), lambda data: bytes(STOCK_SIZE - 7))
        with self.assertRaisesRegex(ValueError, "round-trip"):
            pack_movie(movie(), movie(), lambda data: zlib.compress(b"wrong"))


if __name__ == "__main__":
    unittest.main()
