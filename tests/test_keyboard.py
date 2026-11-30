"""The matrix keyboard in the three images.

QEMU has no model of the keypad scanner, so each image finds it absent,
and every key comes from a "kbd <key> <1|0>" line on the maintenance
port. The line goes through the library's real layout and keymap. A key
is held with a "wait" line in the same write, so no check depends on host
timing.
"""

import re
import time

import diag as dg
import maintimg as mt
import mfboot as mf
from diag import diag_image  # noqa: F401
from maintimg import good_card, good_files, maint_image  # noqa: F401
from mfboot import (READY, TIMEOUT, WAIT_CFG, alone, card, dump, events, kbd, kbd_chord, one,
                    os_files, state)

ABSENT = ("absent", "-8", "-41", "0")
OPEN = re.compile(r"@RC stage=bootagent ev=maint_open [^\n]*\n")
COUNTING = WAIT_CFG.replace(b"default = UOS\n", b"default = UOS\ntimeout = 30\n")
USERS_ON = b"\n[maint]\nrestore_users = on\n"
USERS_DEFAULT = b"default users\n"


def wait_events(vm, name, n, stage="bootagent"):
    """Waits until the console holds `n` markers `name` of `stage`, and returns them."""
    deadline = time.monotonic() + TIMEOUT
    while len(events(vm, name, stage)) < n:
        assert time.monotonic() < deadline, vm.serial
        time.sleep(0.02)
    return events(vm, name, stage)


def keyboard_absent(m):
    assert (m["result"], m["rc"], m["attach"], m["i2c"]) == ABSENT, m
    assert int(m["ms"]) < 1000, m


def menu(vm):
    vm.wait_for(READY, timeout=TIMEOUT)
    state(vm)


# ---- The agent -----------------------------------------------------------


def test_agent_finds_no_keyboard_and_goes_on(board, mfboot_image, test_os, need_mtools,
                                             tmp_path):
    with alone(mfboot_image, board, card(tmp_path, os_files(test_os))) as vm:
        menu(vm)
        keyboard_absent(one(vm, "keyboard"))
        assert one(vm, "input")["live"] == "serial,script"
        _, rows = dump(vm)
        assert rows[0] == "ROBCO MFBOOT AGENT V0.1.0", rows


def test_digit_alt_arrows_and_return(board, mfboot_image, test_os, need_mtools, tmp_path):
    with alone(mfboot_image, board, card(tmp_path, os_files(test_os))) as vm:
        menu(vm)
        kbd(vm, "3")
        vm.wait_for("ev=select index=3", timeout=TIMEOUT)
        assert state(vm)["sel"] == "3"
        kbd_chord(vm, "alt", "i")
        assert state(vm)["sel"] == "2"
        kbd_chord(vm, "alt", "k")
        assert state(vm)["sel"] == "3"
        # The press boots: the next image may own the port before a release line
        # gets its reply, so only the press goes out.
        assert [r.status for r in mf.batch(vm, [f"kbd {mf.KBD['return']} 1"])] == ["ok"]
        wait_events(vm, "choose", 1)
        choose = one(vm, "choose")
        assert (choose["index"], choose["via"]) == ("3", "key"), choose


def test_a_held_arrow_repeats(board, mfboot_image, test_os, need_mtools, tmp_path):
    with alone(mfboot_image, board, card(tmp_path, os_files(test_os))) as vm:
        menu(vm)
        kbd_chord(vm, "alt", "k", 900)
        assert state(vm)["sel"] == "3"


def test_space_stops_the_countdown_and_modifiers_do_not(board, mfboot_image, test_os,
                                                        need_mtools, tmp_path):
    with alone(mfboot_image, board, card(tmp_path, os_files(test_os), cfg=COUNTING)) as vm:
        menu(vm)
        for name in ("shift", "ctrl", "lock", "alt"):
            kbd(vm, name)
        kbd_chord(vm, "alt", "a")
        assert state(vm)["counting"] == "1"
        kbd(vm, "space")
        vm.wait_for("ev=countdown state=stopped", timeout=TIMEOUT)
        assert state(vm)["counting"] == "0"
        assert not events(vm, "choose"), vm.serial


def test_esc_and_back_open_nothing(board, mfboot_image, test_os, need_mtools, tmp_path):
    with alone(mfboot_image, board, card(tmp_path, os_files(test_os), cfg=COUNTING)) as vm:
        menu(vm)
        kbd(vm, "esc")
        vm.wait_for("ev=countdown state=stopped", timeout=TIMEOUT)
        st = state(vm)
        assert (st["counting"], st["maint"]) == ("0", "0"), st
        kbd(vm, "back")
        assert state(vm)["maint"] == "0"
        assert not events(vm, "maint_open"), vm.serial
        for n, close in enumerate(("esc", "back", "q"), 1):
            kbd(vm, "m")
            assert wait_events(vm, "maint_open", n)[-1]["why"] == "key"
            assert state(vm)["maint"] == "1"
            kbd(vm, close)
            wait_events(vm, "maint_close", n)
            assert state(vm)["maint"] == "0"
        assert len(events(vm, "maint_open")) == 3, vm.serial


def test_maintenance_screen_by_keyboard(board, mfboot_image, test_os, need_mtools, tmp_path):
    with alone(mfboot_image, board, card(tmp_path, os_files(test_os))) as vm:
        menu(vm)
        kbd(vm, "m")
        vm.wait_for(OPEN, timeout=TIMEOUT)
        assert state(vm)["maint"] == "1"
        kbd_chord(vm, "alt", "k")
        kbd_chord(vm, "alt", "k")
        kbd(vm, "return")
        assert wait_events(vm, "maint_action", 1)[0]["name"] == "config"


# ---- MAINT.SYS -----------------------------------------------------------


def test_maint_finds_no_keyboard_and_goes_on(board, maint_image, good_card):  # noqa: F811
    with mt.alone(maint_image, board, sd=good_card) as vm:
        got = [m["ev"] for m in vm.markers() if m.get("stage") == "maint"]
        assert got.count("i2c") == 1, vm.serial
        assert got.index("i2c") + 1 == got.index("keyboard"), got
        keyboard_absent(mt.one(vm, "keyboard"))
        assert mt.one(vm, "i2c")["rc"] == "0"


def test_maint_menu_and_question_by_keyboard(board, maint_image, good_files,  # noqa: F811
                                             need_mtools, tmp_path):
    files = dict(good_files)
    files[mt.USERS_DEF] = USERS_DEFAULT
    sd = mt.card(tmp_path, files, cfg=mt.maint_cfg(USERS_ON))
    with mt.alone(maint_image, board, sd=sd) as vm:
        kbd(vm, "5")
        mt.wait_count(vm, "ask", 1)
        kbd(vm, "y")
        m = mt.wait_result(vm, "restore_users", 1)
        assert m["result"] == "ok", m
        kbd(vm, "5")
        mt.wait_count(vm, "ask", 2)
        kbd(vm, "space")
        m = mt.wait_result(vm, "restore_users", 2)
        assert (m["result"], m["why"]) == ("refused", "no"), m


def new_time_year(vm):
    state(vm)
    _, rows = dump(vm)
    assert rows[18].startswith("New time:  "), rows
    return rows[18].split("-")[0]


def test_maint_held_digit_types_once(board, maint_image, good_card):  # noqa: F811
    with mt.alone(maint_image, board, sd=good_card, devices=mt.RTC) as vm:
        mt.start(vm, "set_clock")
        mt.command(vm, "text 2")
        typed = new_time_year(vm)
        kbd(vm, "esc")
        assert mt.wait_result(vm, "set_clock", 1)["why"] == "cancel"
        mt.start(vm, "set_clock")
        kbd(vm, "2", 800)
        assert new_time_year(vm) == typed
        kbd(vm, "esc")
        assert mt.wait_result(vm, "set_clock", 2)["why"] == "cancel"


# ---- DIAG.SYS ------------------------------------------------------------


def test_diag_finds_no_keyboard_and_goes_on(board, diag_image):  # noqa: F811
    with dg.alone(diag_image, board) as vm:
        got = [m["ev"] for m in vm.markers() if m.get("stage") == "diag"]
        assert got.count("i2c") == 1, vm.serial
        assert got.index("i2c") + 1 == got.index("keyboard"), got
        keyboard_absent(dg.one(vm, "keyboard"))


def test_diag_menu_by_keyboard(board, diag_image):  # noqa: F811
    with dg.alone(diag_image, board) as vm:
        kbd_chord(vm, "alt", "k")
        vm.wait_for("ev=select index=2", timeout=TIMEOUT)
        kbd(vm, "7")
        vm.wait_for(re.compile(r"ev=diag name=rng result=[^\n]*\n"), timeout=TIMEOUT)
        kbd(vm, "return")
        vm.wait_for(re.compile(r"(ev=diag name=rng [^\n]*\n[\s\S]*){2}"), timeout=TIMEOUT)
        assert len(dg.results(vm, "rng")) == 2


def kbd_events(vm):
    return [(e["type"], e["code"], e["value"]) for e in dg.events(vm, "input_event")
            if e["source"] == "kbd"]


def wait_kbd_events(vm, n):
    deadline = time.monotonic() + TIMEOUT
    while len(kbd_events(vm)) < n:
        assert time.monotonic() < deadline, vm.serial
        time.sleep(0.02)
    return kbd_events(vm)


def test_diag_input_view_names_the_keyboard(board, diag_image):  # noqa: F811
    with dg.alone(diag_image, board) as vm:
        dg.command(vm, "diag input")
        vm.wait_for("ev=input_view state=open", timeout=TIMEOUT)
        kbd(vm, "a")
        assert wait_kbd_events(vm, 1) == [("char", "0x61", "0")], vm.serial
        state(vm)
        _, rows = dump(vm)
        assert rows[29] == "kbd     char  0x61 'a'", rows
        # SHIFT alone sends nothing: the next event is the next A.
        kbd(vm, "shift")
        kbd(vm, "a")
        assert wait_kbd_events(vm, 2)[1:] == [("char", "0x61", "0")], vm.serial
        # A held character comes once.
        kbd(vm, "y", 800)
        kbd(vm, "a")
        assert wait_kbd_events(vm, 4)[2:] == [("char", "0x79", "0"), ("char", "0x61", "0")], \
            vm.serial
        # A held named key repeats.
        n = len(kbd_events(vm))
        kbd_chord(vm, "alt", "i", 800)
        kbd(vm, "a")
        got = wait_kbd_events(vm, n + 4)
        while got[-1] != ("char", "0x61", "0"):
            got = wait_kbd_events(vm, len(got) + 1)
        held = got[n:-1]
        assert held[0] == ("key", "up", "1") and held[-1] == ("key", "up", "0"), held
        assert len(held) >= 3 and all(e == ("key", "up", "2") for e in held[1:-1]), held
        mf.batch(vm, [f"kbd {mf.KBD['esc']} 1", f"kbd {mf.KBD['esc']} 0"] * 2)
        vm.wait_for(re.compile(r"ev=diag name=input result=[^\n]*\n"), timeout=TIMEOUT)
        m = [e for e in dg.events(vm, "diag") if e["name"] == "input"][-1]
        assert m["why"] == "back2", m
