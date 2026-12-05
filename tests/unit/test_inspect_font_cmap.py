"""Tests for tools/inspect-font-cmap.py.

Builds minimal TrueType fonts in memory (cmap format 4 and format 12) and
checks that the parser returns the glyph ids Wine's dwrite would resolve.
These fixtures pin the per-character glyph ids that the 2026-12-05 missing
glyph investigation depends on.
"""

import contextlib
import importlib.util
import io
import struct
import sys
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
_spec = importlib.util.spec_from_file_location(
    "inspect_font_cmap", REPO / "tools" / "inspect-font-cmap.py")
ifc = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(ifc)


def build_font(cmap_subtables):
    """Build a minimal TTF with the given (platform, encoding, fmt, payload) subtables.

    The payload excludes the 2-byte format field; build_font prepends it.
    Subtable offsets in the encoding records are relative to the cmap table.
    """
    num_tables = 1
    header = struct.pack(">IHHHH", 0x00010000, num_tables, 0, 0, 0)
    table_start = 12 + 16 * num_tables

    n = len(cmap_subtables)
    cmap_body = struct.pack(">HH", 0, n)
    body = b""
    for platform, encoding, fmt, payload in cmap_subtables:
        sub_off = 4 + 8 * n + len(body)
        cmap_body += struct.pack(">HHI", platform, encoding, sub_off)
        body += struct.pack(">H", fmt) + payload
    cmap_table = cmap_body + body

    entry = b"cmap" + struct.pack(">III", 0, table_start, len(cmap_table))
    return header + entry + cmap_table


class Format12Tests(unittest.TestCase):
    def setUp(self):
        # Group 1: katakana block -> gid = 100 + (ch - 0x3040)
        # Group 2: kanji range    -> gid = 200 + (ch - 0x65E0)
        groups = [
            (0x3040, 0x30FF, 100),
            (0x65E0, 0x65FF, 200),
        ]
        count = len(groups)
        group_bytes = b"".join(struct.pack(">III", s, e, g) for s, e, g in groups)
        length = 16 + 12 * count
        # fmt12 layout from the format field: format(2) reserved(2) length(4)
        # language(4) nGroups(4) groups(12*n). payload starts after format.
        payload = struct.pack(">HIII", 0, length, 0, count) + group_bytes
        self.font = build_font([(0, 4, 12, payload)])

    def test_read_tables_finds_cmap(self):
        tables = ifc.read_tables(self.font, 0)
        self.assertIn("cmap", tables)

    def test_format12_lookup(self):
        tables = ifc.read_tables(self.font, 0)
        off, _ = tables["cmap"]
        # first encoding record's subtable offset
        sub_off = struct.unpack_from(">I", self.font, off + 4 + 4)[0]
        fmt = struct.unpack_from(">H", self.font, off + sub_off)[0]
        self.assertEqual(fmt, 12)
        lookup = ifc.parse_format12(self.font, off + sub_off)
        self.assertEqual(lookup(0x30C6), 100 + (0x30C6 - 0x3040))
        self.assertEqual(lookup(0x65E5), 200 + (0x65E5 - 0x65E0))
        self.assertEqual(lookup(0x0041), 0)

    def test_main_reports_gids(self):
        with tempfile.NamedTemporaryFile(suffix=".ttf", delete=False) as fh:
            fh.write(self.font)
            path = fh.name
        buf = io.StringIO()
        old_argv = sys.argv
        sys.argv = ["inspect-font-cmap.py", path]
        try:
            with contextlib.redirect_stdout(buf):
                rc = ifc.main()
        finally:
            sys.argv = old_argv
        self.assertEqual(rc, 0)
        out = buf.getvalue()
        self.assertIn("format=12", out)
        # The fixture covers U+65E5 (gid 205) and the katakana block only, so
        # the sample's remaining characters resolve to glyph 0.
        self.assertIn("gids=[205, 0,", out)
        self.assertIn("zero=本語", out)


class Format4Tests(unittest.TestCase):
    def test_format4_lookup(self):
        # segCount=2: one real segment + the 0xFFFF sentinel.
        seg_count = 2
        seg_x2 = seg_count * 2
        length = 16 + 8 * seg_x2  # header(14)+2 pad + 4 arrays * segX2 bytes... (14+2+4*segX2)
        length = 14 + 2 + 4 * seg_x2
        ends = struct.pack(">HH", 0x30FF, 0xFFFF)
        starts = struct.pack(">HH", 0x3040, 0xFFFF)
        deltas = struct.pack(">hh", 50, 1)
        range_offsets = struct.pack(">HH", 0, 0)
        payload = (
            struct.pack(">HHHHHH", length, 0, seg_x2, seg_x2, 1, 0)
            + ends
            + struct.pack(">H", 0)  # reservedPad
            + starts
            + deltas
            + range_offsets
        )
        base = 64
        data = b"\x00" * base + struct.pack(">H", 4) + payload
        lookup = ifc.parse_format4(data, base)
        self.assertEqual(lookup(0x30C6), 0x30C6 + 50)
        self.assertEqual(lookup(0x3040), 0x3040 + 50)
        self.assertEqual(lookup(0x30FF), 0x30FF + 50)
        self.assertEqual(lookup(0x0041), 0)
        self.assertEqual(lookup(0x3100), 0)


if __name__ == "__main__":
    unittest.main()
