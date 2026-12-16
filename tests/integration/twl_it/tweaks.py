"""`tweak` decorators: change one option of a launched process for one test.

The BlazingMQ paradigm (blazingmq.dev.it.tweaks), reduced to command-line
options. `@tweak.moldrecv.timeout_ms(300)` becomes the pytest mark
`twl_tweak("moldrecv", "timeout_ms", 300)`, and the moldrecv fixture turns
it into `--timeout-ms 300`. Only known options are accepted, so a typo fails
at collection time rather than silently doing nothing.
"""

import pytest

KNOWN_OPTIONS = {
    "moldrecv": {"timeout_ms", "bind", "port"},
}


class _Component:
    def __init__(self, component: str):
        self._component = component

    def __getattr__(self, key: str):
        if key not in KNOWN_OPTIONS[self._component]:
            raise AttributeError(f"unknown {self._component} option: {key}")

        def decorator_factory(value):
            return pytest.mark.twl_tweak(self._component, key, value)

        return decorator_factory


class _Tweak:
    def __getattr__(self, component: str):
        if component not in KNOWN_OPTIONS:
            raise AttributeError(f"unknown component: {component}")
        return _Component(component)


tweak = _Tweak()


def collect(node, component: str) -> dict:
    """Return {option: value} from every twl_tweak mark on `node` for `component`."""
    options = {}
    for mark in node.iter_markers("twl_tweak"):
        mark_component, key, value = mark.args
        if mark_component == component:
            options.setdefault(key, value)  # the closest mark wins
    return options
