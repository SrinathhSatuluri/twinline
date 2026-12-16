#!/usr/bin/env python3
"""Write the seed corpus for the twl_moldparser fuzz target.

The seeds are committed; this script documents how they were made and
regenerates them. Each seed is one MoldUDP64 packet, valid or malformed.
"""

import pathlib
import struct
import sys


def packet(session: bytes, sequence: int, messages: list[bytes], count: int | None = None) -> bytes:
    count = len(messages) if count is None else count
    body = b"".join(struct.pack(">H", len(m)) + m for m in messages)
    return session.ljust(10, b" ")[:10] + struct.pack(">QH", sequence, count) + body


SEEDS = {
    "data_two_messages": packet(b"SESSION001", 1000, [b"A" * 36, b"E" * 31]),
    "data_one_empty_message": packet(b"SESSION001", 1, [b""]),
    "heartbeat": packet(b"SESSION001", 77, [], count=0),
    "end_of_session": packet(b"SESSION001", 78, [], count=0xFFFF),
    "truncated_header": packet(b"SESSION001", 1, [b"x"])[:12],
    "truncated_message": packet(b"SESSION001", 1, [b"hello"])[:-2],
    "trailing_bytes": packet(b"SESSION001", 1, [b"x"]) + b"\x00",
    "sequence_near_max": packet(b"SESSION001", 2**64 - 2, [b"a", b"b"]),
    "sequence_overflow": packet(b"SESSION001", 2**64 - 1, [b"a", b"b"]),
    "count_exceeds_blocks": packet(b"SESSION001", 1, [b"a"], count=3),
}


def main() -> int:
    out = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else (
        pathlib.Path(__file__).parent / "corpus" / "twl_moldparser")
    out.mkdir(parents=True, exist_ok=True)
    for name, data in SEEDS.items():
        (out / name).write_bytes(data)
    print(f"wrote {len(SEEDS)} seeds to {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
