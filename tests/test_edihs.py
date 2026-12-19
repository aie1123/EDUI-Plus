"""Synthetic, privacy-safe examples of the two independently logged UI paths."""
import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from check_edihs import observe

BOOT = "[2026-01-01 11:00:00.000] EDUI-Plus 0.3.15: native Navigation search\n"
NAV = "resource: replaced CockpitExternalPanel:gfx with native SEARCH panel CFX\n"
MARKET = "resource: replaced TradeCargoMenu2:gfx with native commodity SEARCH panel CFX\n"
HOST = "[edihs][INF] [edihs] Applied external override from <mods>/edihs_config.json\n"
PANEL1 = "[edihs][INF] [edihs] OpenFile(CockpitExternalPanel) -> SERVED_VIRTUAL (632398 bytes)\n"
PANEL4 = "[edihs][INF] [edihs] OpenFile(CockpitInternalPanel2) -> SERVED_VIRTUAL (583583 bytes)\n"


class IntegrationLogTests(unittest.TestCase):
    def test_never_count_previous_launch_or_market_as_current_navigation(self):
        result = observe(BOOT + NAV + BOOT + MARKET, HOST + PANEL1 + PANEL4)
        self.assertEqual(result["navigation"], "no lookup observed")
        self.assertTrue(result["edihs_panel_1"])
        self.assertTrue(result["edihs_panel_4"])
        self.assertTrue(result["market"])

    def test_hotkey_and_search_are_independent(self):
        result = observe(BOOT + NAV, HOST + "[edihs] [Hotkey] Opening standalone EDIHS overlay\n")
        self.assertFalse(result["edihs_panel_1"])
        self.assertFalse(result["edihs_panel_4"])
        self.assertTrue(result["edihs_hotkey"])
        self.assertEqual(result["navigation"], "replacement observed")

    def test_skipped_then_retried(self):
        skipped = "resource: CockpitExternalPanel:gfx requested\nresource: CockpitExternalPanel:gfx skipped (entry not ready)\n"
        self.assertEqual(observe(BOOT + skipped, HOST)["navigation"], "skipped")
        self.assertEqual(observe(BOOT + skipped + NAV, HOST)["navigation"], "replacement observed")

    def test_do_not_echo_log_lines_or_infer_visibility(self):
        result = observe(BOOT + NAV, HOST + PANEL1 + "private data\n")
        self.assertNotIn("private data", str(result))
        self.assertTrue(result["edihs_panel_1"])
        self.assertEqual(result["navigation"], "replacement observed")
        self.assertNotIn("visible", str(result))

    def test_reject_unknown_boot(self):
        with self.assertRaises(ValueError):
            observe(NAV, HOST)

    def test_reject_stale_or_inactive_host(self):
        with self.assertRaises(ValueError):
            observe(BOOT + NAV, HOST + PANEL1, host_modified=0)
        with self.assertRaises(ValueError):
            observe(BOOT + NAV, HOST + PANEL1 + "[EDModHost] Log started\n[edchs] ready\n")


if __name__ == "__main__":
    unittest.main()
