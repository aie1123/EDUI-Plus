"""Check native radio texts independently of the search labels and the game."""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
from xml.etree import ElementTree as ET

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import localization
import radio_text as radio


class RadioTextTests(unittest.TestCase):
    def test_locales_keys_and_safe_attributes(self):
        keys = ("source galnet network local volume live stop connecting retry empty_network "
                "empty_local failed paused stopped playing now unavailable loading "
                "restart playback mode resume on_foot sequential shuffle repeat_all repeat_one").split()
        self.assertEqual(len(localization.LOCALES), 7)
        for locale in localization.LOCALES:
            with self.subTest(locale=locale):
                labels = radio.radio_labels(locale)
                self.assertEqual(list(labels), keys)
                self.assertEqual(len({labels[s] for s in ("galnet", "network", "local")}), 3)
                self.assertEqual(len({labels[s] for s in ("sequential", "shuffle", "repeat_all", "repeat_one")}), 4)
                self.assertIn("EDUI-Plus.ini", labels["empty_network"])
                for text in labels.values():
                    self.assertTrue(text)
                    self.assertEqual(ET.fromstring(f'<Label text="{text}"/>').attrib["text"], text)
                self.assertEqual(len(localization.load_catalog(locale, strict=True)), 9)
        self.assertEqual(radio.radio_labels("zh-CN")["now"], "定位当前播放")
        self.assertEqual(radio.radio_labels("zh-CN")["on_foot"], "步行时继续播放")

    def test_galactic_radio_keeps_network_source(self):
        self.assertEqual(radio.radio_labels("en-GB")["network"], "GALACTIC RADIO")
        self.assertEqual(radio.radio_labels("zh-CN")["network"], "银河电台")

    def test_reject_unknown_locale(self):
        with self.assertRaises(ValueError):
            radio.radio_labels("../en-GB")

    def test_editor_wrapping_and_reordering(self):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            (directory / "radio.pot").write_bytes((radio.RADIO / "radio.pot").read_bytes())
            fields = (radio.RADIO / "zh-CN.po").read_text(encoding="utf-8").strip().split("\n\n")
            reordered = "\n\n".join([fields[0], *reversed(fields[1:])])
            text = reordered.replace('msgstr "音源"', 'msgstr ""\n"音"\n"源"')
            (directory / "zh-CN.po").write_text(text, encoding="utf-8-sig")
            expected = radio.radio_labels("zh-CN")
            with patch.object(radio, "RADIO", directory):
                self.assertEqual(list(radio.radio_labels("zh-CN").items()), list(expected.items()))

    def test_release_rejects_invalid_catalog(self):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            (directory / "radio.pot").write_bytes((radio.RADIO / "radio.pot").read_bytes())
            source = (radio.RADIO / "zh-CN.po").read_text(encoding="utf-8")
            broken = [
                source.replace("zh_CN", "en_GB"),
                source.replace('msgctxt "source"', 'msgctxt "local"'),
                source.replace('msgctxt "source"', '#, fuzzy\nmsgctxt "source"'),
                source.replace('msgid "SOURCE"', 'msgid "SOURCES"'),
                source.replace("请在 EDUI-Plus.ini", "请在设置中"),
                source.replace("MP3 或 WAV", "音乐"),
                source[:source.index('msgctxt "loading"')],
            ]
            for text in ("", "%s", "{url}", "$token", "X"*11, "本地音乐文件夹", "<X>", 'A"B', r"A\nB", "X\u200bY"):
                broken.append(source.replace('msgstr "音源"', f'msgstr "{text}"'))
            for index, content in enumerate(broken):
                with self.subTest(index=index), patch.object(radio, "RADIO", directory):
                    (directory / "zh-CN.po").write_text(content, encoding="utf-8")
                    with self.assertRaises(ValueError):
                        radio.radio_labels("zh-CN")


if __name__ == "__main__":
    unittest.main()
