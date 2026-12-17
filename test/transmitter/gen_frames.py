#!/usr/bin/env python3
# Made by: Claude Sonnet 5.5 (AI, by Anthropic)
# Made using: Python 3 standard library (os.urandom, random.SystemRandom, zlib.crc32, csv)
"""Generate random IEEE 802.3 Ethernet frames into a CSV.

Usage: python3 gen_frames.py [N] [outfile]    (defaults: 1000 frames.csv)

frame = preamble(7) + SFD(1) + dst(6) + src(6) + length(2) + payload + pad + FCS(4),
as hex, in wire byte order. FCS and frame_bytes exclude preamble and SFD.
"""
import csv
import os
import random
import sys
import zlib

MIN_LEN, MAX_LEN = 42, 1500   # payload length range
MIN_DATA = 46                 # payload + pad minimum for an untagged frame
PREAMBLE_SFD = b"\x55" * 7 + b"\xd5"

rng = random.SystemRandom()   # backed by os.urandom


def unicast_mac():
    mac = bytearray(os.urandom(6))
    mac[0] &= 0xFE            # clear I/G bit (multicast/broadcast)
    return bytes(mac)


def fmt_mac(mac):
    return mac.hex()


def make_frame():
    dst, src = unicast_mac(), unicast_mac()
    length = rng.randint(MIN_LEN, MAX_LEN)
    payload = os.urandom(length)
    pad = bytes(max(0, MIN_DATA - length))

    body = dst + src + length.to_bytes(2, "big") + payload + pad
    fcs = zlib.crc32(body).to_bytes(4, "little")   # FCS goes LSB first
    return dst, src, length, body + fcs, fcs


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 1000
    out = sys.argv[2] if len(sys.argv) > 2 else "frames.csv"

    with open(out, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["frameno", "frame", "sourcemac", "destmac",
                    "length", "frame_bytes", "crc"])
        for i in range(1, n + 1):
            dst, src, length, frame, fcs = make_frame()
            w.writerow([i, (PREAMBLE_SFD + frame).hex(), fmt_mac(src), fmt_mac(dst),
                        length, len(frame), fcs.hex()])

    print(f"wrote {n} frames to {out}")


if __name__ == "__main__":
    main()
