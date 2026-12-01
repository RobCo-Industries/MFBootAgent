"""The keyboard test: the matrix view, fed by `kbd` lines on the port. QEMU has no chip."""

import os
import re
import time

from diag import (TIMEOUT, alone, batch, command, diag_image, dump, events,  # noqa: F401
                  kbd, results, state)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LAYOUT = os.path.join(ROOT, "external", "robco-core", "docs", "guide", "api", "kbd.md")

# Screen rows: the work area starts on row 19.
ROW_HEAD = 19
ROW_GRID = 20
ROW_COUNT = 28
ROW_LAST = 29
ESC = 56
BACK = 45
LOCK = 21


def layout_keys():
    """The key numbers of the layout table: every table row whose first cell is a number."""
    keys = []
    with open(LAYOUT, encoding="utf-8") as f:
        for line in f:
            m = re.match(r"\|\s*(\d+)\s*\|", line)
            if m:
                keys.append(int(m.group(1)))
    return keys


def open_view(vm):
    before = len(events(vm, "kbd_view"))
    command(vm, "diag keyboard")
    vm.wait_for(re.compile(r"(?:ev=kbd_view state=open [^\n]*\n[\s\S]*?){%d}" % (before + 1)),
                timeout=TIMEOUT)
    return events(vm, "kbd_view")[before]


def keys(vm):
    return events(vm, "kbd_key")


def wait_keys(vm, n):
    """Waits until `n` kbd_key markers came."""
    deadline = time.monotonic() + TIMEOUT
    while len(keys(vm)) < n:
        assert time.monotonic() < deadline, f"{len(keys(vm))} of {n} kbd_key markers"
        time.sleep(0.05)
    return keys(vm)


def feed(vm, lines):
    replies = batch(vm, lines)
    bad = [(line, r.status) for line, r in zip(lines, replies) if r.status != "ok"]
    assert not bad, bad


def press(key):
    return [f"kbd {key} 1", f"kbd {key} 0"]


# Keys per batch. The view takes one event from the 32-event queue per loop
# and a "kbd" line the queue has no room for answers "err full" and is lost,
# so the feed waits for the markers of a batch before the next one.
PACE = 4


def press_all(vm, order):
    """Presses and releases each key of `order`, paced by the view's kbd_key markers."""
    n = len(keys(vm))
    for i in range(0, len(order), PACE):
        part = order[i:i + PACE]
        feed(vm, [line for k in part for line in press(k)])
        n += 2 * len(part)
        wait_keys(vm, n)


def leave(vm):
    """BACK twice from the port: the tap never sees these keys."""
    before = len(results(vm, "keyboard"))
    feed(vm, ["key back", "key back"])
    vm.wait_for(re.compile(r"(?:ev=diag name=keyboard [^\n]*\n[\s\S]*?){%d}" % (before + 1)),
                timeout=TIMEOUT)
    return results(vm, "keyboard")[before]


def rows_now(vm):
    state(vm)
    return dump(vm)[1]


def test_zero_starts_the_keyboard_test(board, diag_image):
    with alone(diag_image, board) as vm:
        command(vm, "char 0")
        vm.wait_for("ev=select index=10 name=keyboard", timeout=TIMEOUT)
        vm.wait_for(re.compile(r"ev=kbd_view state=open [^\n]*\n"), timeout=TIMEOUT)
        view = events(vm, "kbd_view")[0]
        assert (view["status"], view["keys"], view["idle_ms"]) == ("absent", "65", "20000"), view
        st = state(vm)
        assert (st["phase"], st["test"]) == ("test", "keyboard"), st
        rows = dump(vm)[1]
        assert rows[13] == "> 0  KEYBOARD  Every key, one by one", rows
        assert rows[ROW_HEAD].startswith("Keyboard: absent."), rows
        m = leave(vm)
        assert (m["result"], m["status"], m["attach"], m["seen"], m["of"], m["stray"],
                m["why"]) == ("absent", "absent", "-41", "0", "65", "0", "back2"), m
        rows = rows_now(vm)
        assert rows[17].startswith("KEYBOARD: ABSENT. No keyboard chip at 0x34."), rows


def test_the_zero_key_of_the_keyboard_starts_it(board, diag_image):
    with alone(diag_image, board) as vm:
        kbd(vm, "0")
        vm.wait_for(re.compile(r"ev=kbd_view state=open [^\n]*\n"), timeout=TIMEOUT)
        rows = rows_now(vm)
        assert rows[ROW_COUNT] == "Seen 0 of 65. Lock off.", rows
        assert all(k["seen"] == "0" for k in keys(vm)), vm.serial


def test_a_key_is_marked_after_down_and_up(board, diag_image):
    with alone(diag_image, board) as vm:
        open_view(vm)
        feed(vm, ["kbd 22 1"])
        got = wait_keys(vm, 1)
        assert (got[0]["key"], got[0]["down"], got[0]["seen"]) == ("22", "1", "0"), got
        rows = rows_now(vm)
        assert "*A" in rows[ROW_GRID + 2], rows
        feed(vm, ["kbd 22 0"])
        got = wait_keys(vm, 2)
        assert (got[1]["key"], got[1]["down"], got[1]["seen"]) == ("22", "0", "1"), got
        rows = rows_now(vm)
        assert "+A" in rows[ROW_GRID + 2], rows
        assert rows[ROW_COUNT] == "Seen 1 of 65. Lock off.", rows
        assert rows[ROW_LAST] == "Last: key 22 A up", rows


def test_the_modifiers_show(board, diag_image):
    mods = [31, 65, 66, 73, 74, 77]
    with alone(diag_image, board) as vm:
        open_view(vm)
        feed(vm, ["kbd 31 1"])
        wait_keys(vm, 1)
        rows = rows_now(vm)
        assert rows[ROW_GRID + 3].startswith("R3 *SHIFT"), rows
        feed(vm, ["kbd 31 0"])
        wait_keys(vm, 2)
        press_all(vm, mods[1:])
        got = wait_keys(vm, 12)
        want = [(str(k), d) for k in mods for d in ("1", "0")]
        assert [(m["key"], m["down"]) for m in got] == want, got
        assert got[-1]["seen"] == "6", got
        assert not events(vm, "input_event"), vm.serial


def test_the_lock_shows(board, diag_image):
    with alone(diag_image, board) as vm:
        open_view(vm)
        feed(vm, press(LOCK))
        wait_keys(vm, 2)
        assert rows_now(vm)[ROW_COUNT].endswith("Lock on."), vm.serial
        feed(vm, press(LOCK))
        wait_keys(vm, 4)
        assert rows_now(vm)[ROW_COUNT].endswith("Lock off."), vm.serial


def test_a_release_alone_marks_nothing(board, diag_image):
    with alone(diag_image, board) as vm:
        open_view(vm)
        feed(vm, ["kbd 22 0"])
        got = wait_keys(vm, 1)
        assert (got[0]["key"], got[0]["down"], got[0]["seen"]) == ("22", "0", "0"), got
        assert "+A" not in rows_now(vm)[ROW_GRID + 2]


def test_a_spare_position_is_stray(board, diag_image):
    with alone(diag_image, board) as vm:
        open_view(vm)
        feed(vm, press(57))
        got = wait_keys(vm, 2)
        assert [m.get("spare") for m in got] == ["1", "1"], got
        assert re.search(r"ev=kbd_key key=57 down=1 seen=0 spare=1\r?\n", vm.serial), vm.serial
        assert rows_now(vm)[ROW_COUNT].endswith("Stray 2."), vm.serial
        m = leave(vm)
        assert m["stray"] == "2", m


def test_back_then_esc_stays_and_esc_twice_leaves(board, diag_image):
    with alone(diag_image, board) as vm:
        open_view(vm)
        feed(vm, press(BACK) + press(ESC))
        wait_keys(vm, 4)
        assert state(vm)["test"] == "keyboard"
        feed(vm, ["wait 1100"] + press(ESC) + press(ESC))
        vm.wait_for(re.compile(r"ev=diag name=keyboard [^\n]*\n"), timeout=TIMEOUT)
        m = results(vm, "keyboard")[0]
        assert (m["why"], m["seen"]) == ("esc2", "2"), m


def test_every_key_is_seen(board, diag_image):
    layout = layout_keys()
    assert len(layout) == 65 and ESC in layout, layout
    order = [k for k in layout if k != ESC] + [ESC]
    with alone(diag_image, board) as vm:
        open_view(vm)
        press_all(vm, order)
        got = wait_keys(vm, 130)
        assert got[-1]["seen"] == "65", got[-1]
        lock = "on" if order.count(LOCK) % 2 else "off"
        assert rows_now(vm)[ROW_COUNT] == f"Seen 65 of 65. Lock {lock}.", vm.serial
        m = leave(vm)
        assert (m["result"], m["seen"], m["of"], m["stray"]) == ("absent", "65", "65", "0"), m


def test_idle_leaves(board, diag_image):
    with alone(diag_image, board) as vm:
        open_view(vm)
        vm.wait_for(re.compile(r"ev=diag name=keyboard [^\n]*\n"), timeout=TIMEOUT)
        assert results(vm, "keyboard")[0]["why"] == "idle", vm.serial


def test_the_view_starts_empty_each_time(board, diag_image):
    with alone(diag_image, board) as vm:
        open_view(vm)
        leave(vm)
        feed(vm, press(31))
        state(vm)
        assert not keys(vm), vm.serial
        open_view(vm)
        rows = rows_now(vm)
        assert rows[ROW_COUNT] == "Seen 0 of 65. Lock off.", rows
        # A key fed now comes after anything the view kept: only it may show.
        feed(vm, ["kbd 22 1"])
        got = wait_keys(vm, 1)
        assert [(m["key"], m["seen"]) for m in got] == [("22", "0")], got


def test_the_port_still_answers_in_the_view(board, diag_image):
    with alone(diag_image, board) as vm:
        open_view(vm)
        assert state(vm)["test"] == "keyboard"
        _, rows = dump(vm)
        assert rows[ROW_HEAD].startswith("Keyboard: "), rows
        reply = vm.script("diag rng", timeout=TIMEOUT)
        assert reply.status == "err busy", reply
