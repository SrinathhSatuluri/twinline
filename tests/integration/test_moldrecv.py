"""Integration tests for twl_moldrecv: real process, real UDP socket."""

import random
import time

import pytest

from twl_it import mold
from twl_it.tweaks import tweak

SESSION = "SESSION001"


@pytest.mark.quick
def test_breathing(moldrecv):
    moldrecv.send(mold.packet(SESSION, 1, [b"a", b"bc"]))
    moldrecv.send(mold.packet(SESSION, 3, [b"def"]))
    moldrecv.send(mold.end_of_session(SESSION, 4))
    result = moldrecv.wait()
    assert result.returncode == 0, result.stderr
    assert result.summary["packets"] == 3
    assert result.summary["messages"] == 3
    assert result.summary["gaps"] == 0
    assert result.summary["malformed"] == 0
    assert result.summary["next_sequence"] == 4
    assert result.summary["end_of_session"] is True


@pytest.mark.quick
def test_heartbeats_carry_no_messages(moldrecv):
    moldrecv.send(mold.packet(SESSION, 1, [b"a"]))
    moldrecv.send(mold.heartbeat(SESSION, 2))
    moldrecv.send(mold.heartbeat(SESSION, 2))
    moldrecv.send(mold.end_of_session(SESSION, 2))
    result = moldrecv.wait()
    assert result.summary["heartbeats"] == 2
    assert result.summary["messages"] == 1
    assert result.summary["gaps"] == 0


@pytest.mark.pr
def test_gap_is_counted_and_logged(moldrecv):
    moldrecv.send(mold.packet(SESSION, 1, [b"a", b"b"]))
    moldrecv.send(mold.packet(SESSION, 5, [b"e"]))  # 3 and 4 never arrive
    moldrecv.send(mold.end_of_session(SESSION, 6))
    result = moldrecv.wait()
    assert result.summary["gaps"] == 1
    assert result.summary["missing"] == 2
    assert "gap: expected sequence 3, got 5 (2 missing)" in result.stderr


@pytest.mark.pr
@pytest.mark.parametrize(
    "data, status",
    [
        (mold.packet(SESSION, 1, [b"a"])[:12], "TRUNCATED_HEADER"),
        (mold.packet(SESSION, 1, [b"hello"])[:-1], "TRUNCATED_MESSAGE"),
        (mold.packet(SESSION, 1, [b"a"]) + b"\x00", "TRAILING_BYTES"),
        (mold.heartbeat(SESSION, 1) + b"\x00", "HEARTBEAT_WITH_PAYLOAD"),
    ],
)
def test_malformed_packet_is_counted_and_logged(moldrecv, data, status):
    moldrecv.send(data)
    moldrecv.send(mold.end_of_session(SESSION, 1))
    result = moldrecv.wait()
    assert result.summary["malformed"] == 1
    assert status in result.stderr


@pytest.mark.pr
def test_duplicate_packet_is_counted(moldrecv):
    first = mold.packet(SESSION, 1, [b"a"])
    moldrecv.send(first)
    moldrecv.send(first)
    moldrecv.send(mold.end_of_session(SESSION, 2))
    result = moldrecv.wait()
    assert result.summary["duplicates"] == 1
    assert result.summary["messages"] == 2  # counted as received, flagged as duplicate


@pytest.mark.pr
@tweak.moldrecv.timeout_ms(300)
def test_timeout_without_end_of_session(moldrecv):
    moldrecv.send(mold.packet(SESSION, 1, [b"a"]))
    result = moldrecv.wait()
    assert result.returncode == 3
    assert result.summary["end_of_session"] is False
    assert "timed out before end of session" in result.stderr


@pytest.mark.nightly
@tweak.moldrecv.timeout_ms(60_000)
def test_many_packets(moldrecv):
    rng = random.Random(20261216)  # seeded: a failure replays exactly
    sequence, sent_messages = 1, 0
    for i in range(5_000):
        messages = [rng.randbytes(rng.randint(1, 60)) for _ in range(rng.randint(1, 20))]
        moldrecv.send(mold.packet(SESSION, sequence, messages))
        sequence += len(messages)
        sent_messages += len(messages)
        if i % 50 == 0:
            time.sleep(0.001)  # pace so loopback UDP doesn't overflow the receive buffer
    moldrecv.send(mold.end_of_session(SESSION, sequence))
    result = moldrecv.wait(timeout=120)
    assert result.returncode == 0, result.stderr
    assert result.summary["malformed"] == 0
    assert result.summary["gaps"] == 0, "loopback dropped packets; see the pacing above"
    assert result.summary["messages"] == sent_messages
