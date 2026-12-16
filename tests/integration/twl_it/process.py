"""Process wrappers for the binaries under test."""

import json
import selectors
import socket
import subprocess
import time
from dataclasses import dataclass, field
from pathlib import Path


@dataclass
class Result:
    returncode: int
    summary: dict
    stdout: str
    stderr: str


@dataclass
class MoldRecv:
    """A running twl_moldrecv process listening on a UDP port."""

    binary: Path
    options: dict = field(default_factory=dict)
    startup_timeout: float = 10.0

    def __post_init__(self):
        args = [str(self.binary)]
        for key, value in self.options.items():
            args += ["--" + key.replace("_", "-"), str(value)]
        self._proc = subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        self.port = self._wait_for_listening()
        self._sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._result = None

    def _wait_for_listening(self) -> int:
        selector = selectors.DefaultSelector()
        selector.register(self._proc.stdout, selectors.EVENT_READ)
        deadline = time.monotonic() + self.startup_timeout
        while time.monotonic() < deadline:
            if selector.select(timeout=deadline - time.monotonic()):
                line = self._proc.stdout.readline()
                if line.startswith("LISTENING port="):
                    return int(line.split("=", 1)[1])
                if not line:
                    break
        self._proc.kill()
        _, stderr = self._proc.communicate()
        raise RuntimeError(f"twl_moldrecv did not start: {stderr}")

    def send(self, data: bytes) -> None:
        self._sock.sendto(data, ("127.0.0.1", self.port))

    def wait(self, timeout: float = 30.0) -> Result:
        """Wait for the process to exit and return its parsed summary."""
        if self._result is None:
            stdout, stderr = self._proc.communicate(timeout=timeout)
            summary = {}
            for line in stdout.splitlines():
                if line.startswith("SUMMARY "):
                    summary = json.loads(line[len("SUMMARY "):])
            self._result = Result(self._proc.returncode, summary, stdout, stderr)
        return self._result

    def stop(self) -> None:
        self._sock.close()
        if self._proc.poll() is None:
            self._proc.kill()
            self._proc.communicate()
