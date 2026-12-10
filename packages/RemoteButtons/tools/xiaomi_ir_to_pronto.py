#!/usr/bin/env python3
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

"""Converts the Xiaomi IR database of hardware/xiaomi RemoteButtons to Pronto hex for Google TV
remotes, keeping its brands, ranks and code set ids:

    xiaomi_ir_to_pronto.py \\
        hardware/xiaomi/packages/RemoteButtons/assets/xiaomi_ir.sqlite \\
        device/amlogic/common/packages/RemoteButtons/assets/google_ir.sqlite \\
        --stock <MiTvSetupCustomizer assets>

The Xiaomi database only keeps the power and volume buttons. With --stock pointing at the assets of
the stock MiTvSetupCustomizer app it was made from (as in Xiaomi TV Box S firmware), code sets also
get the input button of the same stock remote.

Bump GoogleRemoteProgrammer's DATABASE version along with --version when the output changes.

Xiaomi key format, as decoded from the database:

Key: [n u8][n bytes: own descriptor, overrides the set's if n > 0][data]; "A&B" is two codes the
button alternates between (toggle bit). Descriptor 00FF: [00 FF][carrier/10 u16], keys are
comma-separated microseconds. Durations below are carrier cycles at carrier/10 * 10 Hz.

Shared header: [family u8][n u8][carrier/10 u16][count u8: frames per press][gapOnly u8: 1 = period
is the gap after the frame, 0 = period is the whole frame][period u16].

Family 00 (pulse-distance protocols: NEC, Samsung, Sony, Panasonic, ...), n = data bytes:
[zero mark,space u16 x2][one mark,space u16 x2][stop u8: append zero's first duration]
[spaceFirst u8: bits are space,mark (Sony)][L u8][leader durations]
[N u8][(byte index, bit count) pairs; other bytes use 8 bits]
[M u8][entries: [len u8][after byte index, FF = at end][durations]]
[R u8: 0 = none | 1 [len u8][repeat-frame durations]]. Data bits LSB first. Durations alternate
mark/space; bit 15 is a flag of unknown meaning on a few long gaps (masked).

Family 01 (symbol tables: RC5, RC6, ...), n = symbol count:
[T u8][symbols: [len u8][u16 each: bit 15 set = mark, else space]][R as above]. Key data = symbol
indices packed MSB first, 1 bit each for 2 symbols, 2 for up to 4, 4 for more. A leading space
belongs to the idle time and is dropped.
"""

import argparse
import math
import os
import sqlite3
import sys
import xml.etree.ElementTree as ElementTree

PRONTO_CLOCK_US = 0.241246


def rnd(x):
    """Round half up, like Kotlin's roundToInt."""
    return math.floor(x + 0.5)


class Unsupported(Exception):
    pass


def u16(b, i):
    return (b[i] << 8) | b[i + 1]


# ---------------------------------------------------------------- family 00

def parse00(b):
    d = {"nbytes": b[1], "carrier": u16(b, 2) * 10, "count": b[4], "gap_only": b[5],
         "period": u16(b, 6)}
    d["zero"] = (u16(b, 8), u16(b, 10))
    d["one"] = (u16(b, 12), u16(b, 14))
    i = 16
    d["stop"] = b[i]
    d["space_first"] = b[i + 1]
    n = b[i + 2]
    d["lead"] = [u16(b, j) for j in range(i + 3, i + 3 + n, 2)]
    i += 3 + n
    n = b[i]
    bits = b[i + 1:i + 1 + n]
    d["bits"] = {bits[k]: bits[k + 1] for k in range(0, n, 2)}
    i += 1 + n
    n = b[i]
    ins, j = {}, i + 1
    while j < i + 1 + n:
        ln = b[j]
        ins.setdefault(b[j + 1], []).extend(u16(b, k) for k in range(j + 2, j + 1 + ln, 2))
        j += 1 + ln
    if j != i + 1 + n:
        raise Unsupported("bad insertion list")
    d["insert"] = ins
    i += 1 + n
    d["repeat"] = None
    if b[i]:
        n = b[i + 1]
        d["repeat"] = [u16(b, k) for k in range(i + 2, i + 2 + n, 2)]
        i += 2 + n
    else:
        i += 1
    if i != len(b):
        raise Unsupported("trailing bytes")
    return d


def alternating(values, first_mark=True):
    """Durations alternating mark/space -> signed list."""
    out, mark = [], first_mark
    for v in values:
        v &= 0x7FFF  # flag of unknown meaning on some long gaps
        out.append(v if mark else -v)
        mark = not mark
    return out


def frame00(d, data):
    if len(data) != d["nbytes"]:
        raise Unsupported("data length")
    sig = alternating(d["lead"])
    pairs = {0: d["zero"], 1: d["one"]}
    sf = d["space_first"]
    for idx, byte in enumerate(data):
        nbits = d["bits"].get(idx, 8)
        for k in range(nbits):  # LSB first
            a, c = pairs[(byte >> k) & 1]
            sig += [-a, c] if sf else [a, -c]
        if idx in d["insert"]:
            sig += alternating(d["insert"][idx], first_mark=next_is_mark(sig))
    if d["stop"]:
        a = d["zero"][0]
        sig.append(-a if sf else a)
    if 0xFF in d["insert"]:
        sig += alternating(d["insert"][0xFF], first_mark=next_is_mark(sig))
    return sig


def next_is_mark(sig):
    return not sig or sig[-1] < 0


# ---------------------------------------------------------------- family 01

def parse01(b):
    d = {"nsym": b[1], "carrier": u16(b, 2) * 10, "count": b[4], "gap_only": b[5],
         "period": u16(b, 6)}
    n = b[8]
    syms, j = [], 9
    while j < 9 + n:
        ln = b[j]
        vals = [u16(b, k) for k in range(j + 1, j + 1 + ln, 2)]
        syms.append([(v & 0x7FFF) if v & 0x8000 else -v for v in vals])
        j += 1 + ln
    if j != 9 + n:
        raise Unsupported("bad symbol table")
    d["symbols"] = syms
    i = 9 + n
    d["repeat"] = None
    if b[i]:
        n = b[i + 1]
        d["repeat"] = [u16(b, k) for k in range(i + 2, i + 2 + n, 2)]
        i += 2 + n
    else:
        i += 1
    if i != len(b):
        raise Unsupported("trailing bytes 01")
    return d


def frame01(d, data):
    ns = len(d["symbols"])
    width = 1 if ns <= 2 else 2 if ns <= 4 else 4
    bits = "".join(f"{x:08b}" for x in data)
    need = d["nsym"] * width
    if len(bits) < need:
        raise Unsupported("data too short")
    sig = []
    for k in range(d["nsym"]):
        s = int(bits[k * width:(k + 1) * width], 2)
        if s >= ns:
            raise Unsupported("symbol index")
        sig += d["symbols"][s]
    return sig


# ---------------------------------------------------------------- common

def merge(sig):
    out = []
    for v in sig:
        if v == 0:
            continue
        if out and (out[-1] > 0) == (v > 0):
            out[-1] += v
        else:
            out.append(v)
    return out


def finish(sig, d, min_gap):
    """Frame -> mark/space list padded to the frame period."""
    sig = merge(sig)
    while sig and sig[0] < 0:  # a leading space is part of the idle time
        sig = sig[1:]
    if not sig:
        raise Unsupported("empty frame")
    length = sum(abs(v) for v in sig)
    if d["gap_only"]:
        gap = d["period"]
    else:
        gap = d["period"] - length
    gap = max(gap, min_gap)
    sig = merge(sig + [-gap])
    return [abs(v) for v in sig]


def decode(descriptor, key):
    """(carrier Hz, once durations, repeat durations) in carrier cycles."""
    kb = bytes.fromhex(key)
    if kb[0]:
        desc = kb[1:1 + kb[0]]
        data = kb[1 + kb[0]:]
    else:
        desc = bytes.fromhex(descriptor)
        data = kb[1:]
    if desc[0] == 0x00 and desc[1] == 0xFF:
        raise Unsupported("raw")  # handled elsewhere
    if desc[0] == 0x00:
        d = parse00(desc)
        frame = frame00(d, data)
    elif desc[0] == 0x01:
        d = parse01(desc)
        frame = frame01(d, data)
    else:
        raise Unsupported("family %02x" % desc[0])
    min_gap = 400  # cycles, ~10 ms
    once = finish(frame, d, min_gap) * d["count"]
    repeat = finish(alternating(d["repeat"]), d, min_gap) if d.get("repeat") else []
    return d["carrier"], once, repeat


def decode_raw(descriptor, key):
    """00FF: carrier word, comma-separated microseconds."""
    hz = u16(bytes.fromhex(descriptor), 2) * 10
    us = [int(x) for x in key.split(",")]
    cycles = [max(1, rnd(v * hz / 1e6)) for v in us]
    if len(cycles) % 2:
        cycles.append(rnd(0.01 * hz))
    return hz, cycles, []


def pronto(hz, once, repeat):
    w = rnd(1e6 / (hz * PRONTO_CLOCK_US))
    # Pronto counts in cycles of its own (rounded) carrier: rescale
    f = 1e6 / (w * PRONTO_CLOCK_US)
    sc = lambda xs: [min(0xFFFF, max(1, rnd(x * f / hz))) for x in xs]
    words = [0, w, len(once) // 2, len(repeat) // 2] + sc(once) + sc(repeat)
    return " ".join(f"{x:04X}" for x in words)


def convert(descriptor, key):
    """Pronto text for one key; '&' alternates become 'A,B'."""
    parts = key.split("&")
    out = []
    for part in parts:
        out.append(decode_raw(descriptor, part) if "," in part else decode(descriptor, part))
    if len(out) == 1:
        return pronto(*out[0])
    # Alternating codes must be repeat-only for the Google remote
    return ",".join(pronto(hz, [], once) for hz, once, rep in out)


# ---------------------------------------------------------------- database

KEYS = ("power", "vol_up", "vol_down")


# Stock key id of the input button, see ir_key.xml
STOCK_INPUT = 111


def stock_keys(assets, key_id):
    """{code set id: key} of the stock remotes with [key_id], from ir_remote_controller.xml."""
    keys = {}
    root = ElementTree.parse(os.path.join(assets, "ir_remote_controller.xml")).getroot()
    for remote in root.iter("remote_controller"):
        for key in remote.iter("key"):
            if int(key.findtext("id")) == key_id and key.findtext("pulse"):
                keys[int(remote.findtext("id"))] = key.findtext("pulse")
    return keys


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("xiaomi", help="xiaomi_ir.sqlite")
    parser.add_argument("output", help="database to write")
    parser.add_argument("--version", type=int, default=2, help="PRAGMA user_version to set")
    parser.add_argument("--stock", help="MiTvSetupCustomizer assets, for input buttons")
    args = parser.parse_args()

    if os.path.exists(args.output):
        os.remove(args.output)
    src = sqlite3.connect(f"file:{args.xiaomi}?mode=ro", uri=True)
    dst = sqlite3.connect(args.output)
    dst.executescript(
        """
        CREATE TABLE brand (id INTEGER PRIMARY KEY, name TEXT NOT NULL, initial TEXT NOT NULL);
        CREATE TABLE type_brand_rank (type INTEGER, brand INTEGER, rank INTEGER);
        CREATE TABLE brand_code_set (type INTEGER, brand INTEGER, code_set INTEGER, rank INTEGER);
        CREATE TABLE code_set (id INTEGER PRIMARY KEY, descriptor TEXT,
                               power TEXT, vol_up TEXT, vol_down TEXT, input TEXT);
        CREATE INDEX brand_code_set_idx ON brand_code_set (type, brand, rank);
        """
    )

    stock_input = stock_keys(args.stock, STOCK_INPUT) if args.stock else {}
    converted, failed, inputs = 0, 0, 0
    for row_id, descriptor, *keys in src.execute(
        f"SELECT id, descriptor, {', '.join(KEYS)} FROM code_set ORDER BY id"
    ):
        try:
            pronto_keys = [convert(descriptor, k) if k else None
                           for k in (*keys, stock_input.get(row_id))]
        except (Unsupported, ValueError, IndexError) as e:
            print(f"code set {row_id}: {e!r}, dropped", file=sys.stderr)
            failed += 1
            continue
        dst.execute("INSERT INTO code_set VALUES (?, NULL, ?, ?, ?, ?)", (row_id, *pronto_keys))
        converted += 1
        inputs += pronto_keys[-1] is not None

    dst.executemany("INSERT INTO brand VALUES (?, ?, ?)",
                    src.execute("SELECT id, name, initial FROM brand"))
    dst.executemany("INSERT INTO type_brand_rank VALUES (?, ?, ?)",
                    src.execute("SELECT type, brand, rank FROM type_brand_rank"))
    dst.executemany(
        "INSERT INTO brand_code_set VALUES (?, ?, ?, ?)",
        src.execute("SELECT type, brand, code_set, rank FROM brand_code_set"),
    )
    # Forget what refers to dropped code sets
    dst.execute("DELETE FROM brand_code_set WHERE code_set NOT IN (SELECT id FROM code_set)")
    dst.execute(f"PRAGMA user_version = {args.version}")
    dst.commit()
    dst.execute("VACUUM")
    dst.close()
    print(f"{converted} code sets converted, {failed} dropped, {inputs} with input",
          file=sys.stderr)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
