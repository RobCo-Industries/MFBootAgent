"""wait_count() waits on the console, not on the port. No QEMU needed.

The console and the port are two streams with one reader each. The port
can hold a reply while the console still holds half of the marker the
image printed before that reply. This fake machine holds that state.
"""

import threading

import pytest

import maintimg
from harness.boot import Vm

HEAD = b"@RC stage=maint ev=ready\r\n@RC stage=maint ev=ask what=restore_users"
TAIL = b" from=/UOS/SYSUAF.DEF to=/UOS/SYSUAF.DAT size=140\r\n"
PORT = b"state phase=tool tool=restore_users pending=0\r\nok\r\n"


class FakeVm(Vm):
    """A Vm with a fixed capture and no sockets or QEMU."""

    def __init__(self, *bufs):
        self._bufs = [bytearray(b) for b in bufs]
        self._cond = threading.Condition()


def append(vm, data):
    with vm._cond:
        vm._bufs[0] += data
        vm._cond.notify_all()


def test_old_read_finds_nothing():
    vm = FakeVm(HEAD, PORT)
    assert vm.lines(port=1)[-1] == "ok"
    assert maintimg.events(vm, "ask") == []


def test_wait_count_returns_the_marker_once_the_line_ends():
    vm = FakeVm(HEAD, PORT)
    timer = threading.Timer(0.1, append, (vm, TAIL))
    timer.start()
    try:
        a = maintimg.wait_count(vm, "ask", 1)[0]
    finally:
        timer.cancel()
    assert (a["what"], a["from"], a["to"], a["size"]) == \
        ("restore_users", "/UOS/SYSUAF.DEF", "/UOS/SYSUAF.DAT", "140"), a


def test_wait_count_fails_with_the_serial_text(monkeypatch):
    vm = FakeVm(HEAD, PORT)
    monkeypatch.setattr(maintimg, "TIMEOUT", 0.2)
    with pytest.raises(AssertionError) as e:
        maintimg.wait_count(vm, "ask", 1)
    assert "ev=ask what=restore_users" in str(e.value)
