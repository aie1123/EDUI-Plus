"""Offline checks of the PO build interface. No game files or third-party packages."""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import localization as l10n


class CatalogTests(unittest.TestCase):
    def test_seven_languages_and_stable_keys(self):
        languages = {"en-GB", "fr-FR", "de-DE", "ru-RU", "es-ES", "pt-BR", "zh-CN"}
        self.assertEqual(set(l10n.LOCALES), languages)
        keys = {"search", "clear_search", "locations", "commodities", "space", "del", "next", "results", "back"}
        for language in languages:
            with self.subTest(language=language):
                labels = l10n.load_catalog(language, strict=True)
                self.assertEqual(labels.keys(), keys)
                self.assertTrue(all(labels.values()))
                if language != "en-GB":
                    self.assertNotEqual(labels["search"], self.english["search"])

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.po = self.folder / "zh-CN.po"
        self.template = self.folder / "edui-plus.pot"
        self.template.write_bytes((l10n.DIRECTORY / self.template.name).read_bytes())
        self.source = (l10n.DIRECTORY / self.po.name).read_text(encoding="utf-8")
        self.english = l10n.load_catalog("en-GB", strict=True)

    def check_draft(self, draft):
        self.po.write_text(draft, encoding="utf-8")
        with patch.object(l10n, "DIRECTORY", self.folder):
            result = l10n.load_catalog("zh-CN")
            self.assertEqual(result["search"], "SEARCH")
            self.assertEqual(result["clear_search"], "清空搜索")
            with self.assertRaises(ValueError):
                l10n.load_catalog("zh-CN", strict=True)

    def test_draft_fallback_but_release_rejects_missing_fuzzy_empty_or_stale(self):
        self.check_draft(self.source.replace('msgstr "搜索"', 'msgstr ""'))
        self.check_draft(self.source.replace('msgid "SEARCH"', 'msgid "FIND"'))
        self.check_draft(self.source.replace('msgctxt "search"', '#, c-format, fuzzy\nmsgctxt "search"'))
        blocks = self.source.split("\n\n")
        self.check_draft("\n\n".join(block for block in blocks if 'msgctxt "search"' not in block))

    def test_missing_file_and_unknown_locale(self):
        with patch.object(l10n, "DIRECTORY", self.folder):
            for locale in ("zh-CN", "unknown"):
                self.assertEqual(l10n.load_catalog(locale), self.english)
                with self.assertRaises((ValueError, FileNotFoundError)):
                    l10n.load_catalog(locale, strict=True)

    def test_editor_wrapping_bom_and_reordering(self):
        blocks = self.source.replace('msgstr "搜索"', 'msgstr ""\n"搜"\n"索"').split("\n\n")
        reordered = "\n\n".join([blocks[0], *reversed(blocks[1:])])
        self.po.write_text(reordered, encoding="utf-8-sig")
        expected = l10n.load_catalog("zh-CN")
        with patch.object(l10n, "DIRECTORY", self.folder):
            self.assertEqual(l10n.load_catalog("zh-CN", strict=True), expected)

    def test_invalid_labels_fail_even_in_draft_builds(self):
        for bad in ("X"*9, "搜索地点名", "%s", "{0}", "$GAME;", "<text>", "X&Y", " 搜索", 'A"B',
                    "X\u200bY", "X\u202eY", r'X\"Y', r"X\nY", r"X\qY", r"\u0061", r"\\"):
            with self.subTest(label=bad), patch.object(l10n, "DIRECTORY", self.folder):
                self.po.write_text(self.source.replace('msgstr "搜索"', f'msgstr "{bad}"'), encoding="utf-8")
                with self.assertRaises(ValueError):
                    l10n.load_catalog("zh-CN")

    def test_reject_broken_header_duplicate_unknown_and_plural(self):
        with patch.object(l10n, "DIRECTORY", self.folder):
            for bad in (self.source.replace("zh_CN", "fr_FR"), self.source.replace("UTF-8", "UTF-16"),
                        self.source.replace('msgctxt "del"', 'msgctxt "search"'),
                        self.source.replace('msgctxt "del"', 'msgctxt "other"'),
                        self.source.replace('msgid "DEL"', 'msgid "DEL"\nmsgid "DEL"'),
                        self.source.replace('msgid "DEL"', 'msgid_plural "DEL"')):
                with self.subTest(catalog=bad), self.assertRaises(ValueError):
                    self.po.write_text(bad, encoding="utf-8")
                    l10n.load_catalog("zh-CN", strict=True)


if __name__ == "__main__":
    unittest.main()
