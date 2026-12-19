"""Check name-only observations, language switches and separate Probe sessions."""
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from compare_ui_sessions import sessions, summarize


def row(s, name, key="", stage="observed", kind="panel"):
    return json.dumps(dict(schema=1, session=str(s), kind=kind, name=name, sha256=key * 64, stage=stage))


class Comparison(unittest.TestCase):
    def test_sessions(self):
        lines = [row(0, "standalone", kind="session"), row(0, "Ignored:gfx", "a")]
        for i in (1, 2):
            lines += [row(i, "subscriber", kind="session"), row(i, "ready", kind="status"),
                      row(i, "Market:gfx", "a"), row(i, "Market:gfx", str(i), "replaced"),
                      row(i, "Market:gfx", str(i)), row(i, "Changed:gfx", str(i)),
                      row(i, "Missing:gfx"), row(i, "Only%d:gfx" % i, "e")]
        lines.extend([row(2, "zh-CN", kind="locale"), row(1, "Stale:gfx", "e"), '{"schema":'])
        result = summarize(sessions(lines))
        self.assertEqual(result["sessions"], 2)
        self.assertEqual(result["language"], "zh-CN")
        self.assertEqual(result["changed_originals"], ["Changed:gfx"])
        self.assertEqual(result["replaced"], ["Market:gfx"])
        self.assertEqual(result["insufficient_evidence"], ["Missing:gfx"])
        self.assertEqual(result["only_this_session"], ["Only2:gfx"])
        self.assertEqual(result["only_previous_session"], ["Only1:gfx"])

    def test_partial(self):
        self.assertEqual(summarize(sessions(["null", "{}"])), {"sessions": 0})
        result = summarize(sessions([row(1, "standalone", kind="session"), row(1, "private/path:gfx")]))
        self.assertEqual(result["observed"], [])
        self.assertNotIn("changed_originals", result)


if __name__ == "__main__":
    unittest.main()
