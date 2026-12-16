"""Build MoldUDP64 downstream packets (NASDAQ MoldUDP64 specification)."""

import struct

HEADER_SIZE = 20
HEARTBEAT_COUNT = 0
END_OF_SESSION_COUNT = 0xFFFF


def packet(session: str, sequence: int, messages: list[bytes], count: int | None = None) -> bytes:
    """Return one packet: 10-byte session, 8-byte sequence, 2-byte count, blocks."""
    count = len(messages) if count is None else count
    header = session.encode("ascii").ljust(10, b" ")[:10] + struct.pack(">QH", sequence, count)
    return header + b"".join(struct.pack(">H", len(m)) + m for m in messages)


def heartbeat(session: str, next_sequence: int) -> bytes:
    return packet(session, next_sequence, [], count=HEARTBEAT_COUNT)


def end_of_session(session: str, next_sequence: int) -> bytes:
    return packet(session, next_sequence, [], count=END_OF_SESSION_COUNT)
