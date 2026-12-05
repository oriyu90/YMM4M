#!/usr/bin/env python3
"""Inspect OpenType cmap subtables of a font file (OTF/TTF/TTC).

Reports, for every cmap encoding record, the format and the glyph ids that
Wine's dwrite would return for a sample Japanese string. The sample matches
the characters that YMM4 4.57 renders as .notdef boxes (U+30C6 / U+30C8).

Usage: python3 inspect-font-cmap.py <font-file> [face-index]
"""
import struct
import sys


def read_tables(data, face_index=0):
    if data[:4] == b"ttcf":
        num_fonts = struct.unpack_from(">I", data, 8)[0]
        offsets = struct.unpack_from(f">{num_fonts}I", data, 12)
        offset = offsets[face_index]
    else:
        offset = 0
    num_tables = struct.unpack_from(">H", data, offset + 4)[0]
    tables = {}
    for i in range(num_tables):
        rec = offset + 12 + 16 * i
        tag = data[rec:rec + 4].decode("latin-1")
        off, length = struct.unpack_from(">II", data, rec + 8)
        tables[tag] = (off, length)
    return tables


def parse_format4(data, off):
    # Layout matches Wine's dlls/dwrite/opentype.c: format@0, length@2,
    # language@4, segCountX2@6, searchRange@8, entrySelector@10,
    # rangeShift@12, endCode[]@14.
    length = struct.unpack_from(">H", data, off + 2)[0]
    seg_count_x2 = struct.unpack_from(">H", data, off + 6)[0]
    seg_count = seg_count_x2 // 2
    ends = struct.unpack_from(f">{seg_count}H", data, off + 14)
    starts = struct.unpack_from(f">{seg_count}H", data, off + 16 + seg_count_x2)
    deltas = struct.unpack_from(f">{seg_count}h", data, off + 16 + 2 * seg_count_x2)
    range_offsets = struct.unpack_from(f">{seg_count}H", data, off + 16 + 3 * seg_count_x2)
    array_off = off + 16 + 4 * seg_count_x2

    def lookup(ch):
        idx = None
        for i in range(seg_count):
            if starts[i] <= ch <= ends[i]:
                idx = i
                break
        if idx is None:
            return 0
        ro = range_offsets[idx]
        if ro == 0:
            return (ch + deltas[idx]) & 0xFFFF
        index = ro // 2 + (ch - starts[idx]) + idx - seg_count
        if array_off + index * 2 + 2 > len(data):
            return 0
        glyph = struct.unpack_from(">H", data, array_off + index * 2)[0]
        if glyph == 0:
            return 0
        return (glyph + deltas[idx]) & 0xFFFF

    return lookup


def parse_format12(data, off):
    groups = struct.unpack_from(">I", data, off + 12)[0]
    entries = list(struct.iter_unpack(">III", data[off + 16:off + 16 + groups * 12]))

    def lookup(ch):
        for start, end, gid in entries:
            if start <= ch <= end:
                return gid + (ch - start)
        return 0

    return lookup


def parse_format0(data, off):
    glyphs = struct.unpack_from(">256B", data, off + 6)

    def lookup(ch):
        return glyphs[ch] if ch < 256 else 0

    return lookup


def parse_format6(data, off):
    first, count = struct.unpack_from(">HH", data, off + 6)
    glyphs = struct.unpack_from(f">{count}H", data, off + 10)

    def lookup(ch):
        if first <= ch < first + count:
            return glyphs[ch - first]
        return 0

    return lookup


def main():
    path = sys.argv[1]
    face_index = int(sys.argv[2]) if len(sys.argv) > 2 else 0
    data = open(path, "rb").read()
    tables = read_tables(data, face_index)
    if "cmap" not in tables:
        print("no cmap table")
        return 1
    off, _ = tables["cmap"]
    num_records = struct.unpack_from(">H", data, off + 2)[0]
    sample = "日本語テストあいうえお"
    print(f"file={path} face={face_index} cmap records={num_records}")
    for i in range(num_records):
        rec_off = off + 4 + 8 * i
        platform, encoding, sub_off = struct.unpack_from(">HHI", data, rec_off)
        fmt = struct.unpack_from(">H", data, off + sub_off)[0]
        if fmt == 0:
            lookup = parse_format0(data, off + sub_off)
        elif fmt == 4:
            lookup = parse_format4(data, off + sub_off)
        elif fmt == 6:
            lookup = parse_format6(data, off + sub_off)
        elif fmt == 12:
            lookup = parse_format12(data, off + sub_off)
        else:
            print(f"  platform={platform} encoding={encoding} format={fmt} (not parsed)")
            continue
        gids = [lookup(ord(ch)) for ch in sample]
        zeros = [ch for ch, g in zip(sample, gids) if g == 0]
        print(f"  platform={platform} encoding={encoding} format={fmt} "
              f"gids={gids} zero={''.join(zeros) or '-'}")
        if fmt == 4:
            print(f"      segs={len(lookup.__closure__[0].cell_contents) if False else ''}", end="")
    return 0


if __name__ == "__main__":
    sys.exit(main())
