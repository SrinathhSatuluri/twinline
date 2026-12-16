"""pytest configuration and stock fixtures for TwinLine integration tests."""

import os
from pathlib import Path

import pytest

from twl_it import tweaks
from twl_it.process import MoldRecv


def pytest_addoption(parser):
    parser.addoption(
        "--twl-build-dir",
        default=os.environ.get("TWL_BUILD_DIR", str(Path(__file__).parents[2] / "build" / "debug")),
        help="CMake build directory holding the binaries under test",
    )


@pytest.fixture(scope="session")
def build_dir(request) -> Path:
    path = Path(request.config.getoption("--twl-build-dir")).resolve()
    if not path.is_dir():
        pytest.fail(f"build directory not found: {path} (pass --twl-build-dir)")
    return path


@pytest.fixture
def moldrecv(request, build_dir):
    """Launch twl_moldrecv on a free loopback port; stop it after the test.

    Options come from `@tweak.moldrecv.<option>(value)` decorators.
    """
    binary = build_dir / "apps" / "twl_moldrecv"
    if not binary.exists():
        pytest.fail(f"binary not found: {binary}")
    options = {"bind": "127.0.0.1", "port": 0, "timeout_ms": 10_000}
    options.update(tweaks.collect(request.node, "moldrecv"))
    process = MoldRecv(binary, options)
    yield process
    process.stop()
