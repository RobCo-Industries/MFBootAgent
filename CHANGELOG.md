# Changelog

All notable changes to MFBootAgent are listed here.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.1.0] - 2026-12-09

### Added

- `hold` and `go` on the maintenance port of `MAINT.SYS`. Every reader of the image takes its events through the hold, so a key kept behind a `tool` request reaches that tool. `tool_drop` now has tests.
- `hold` and `go` on the agent's maintenance port, on the boot menu and on the maintenance screen. The lines between them act as one. `state` counts the kept events in `pending`.
- `hold` and `go` on the maintenance port of `DIAG.SYS`. The menu takes the lines between them as one, so a QEMU test can send two lines that act together. The main loop keeps reading the port and the keyboard while the kept events replay after `go`, and the events it reads then come after the kept ones.
- A second stage built on RobCo-Core, as a sealed `BOOT` image of subtype 4 linked at `0x00200000`.
- Entry with the trust rule. Alone, the stage cold-boots. After a first stage, the screen continues below the earlier text.
- A self check of the image, reported and not enforced.
- The boot volume by `fs_mount_boot()`.
- `/ROBCO/BOOT.CFG` with `[boot] default` and `timeout`, and up to 8 `[entry NAME]` sections with `path` and `cmdline`.
- The boot menu on the screen and the serial console, with UP, DOWN, digits, ENTER, R and a countdown.
- Loading the chosen entry into the OS slot, the boot info update and the handoff.
- An error line under the menu when a load fails, and the halted state when no card or volume is usable.
- The maintenance port with `state`, `dump` and `reboot`.
- Host tests, QEMU tests on four boards, a test operating image and CI.
- A hardware checklist section in `docs/TESTING.md` that points to the chain's checklist in UOS.
- Whole-chain tests behind RETROS-BIOS: the diagnostics image from the menu, and the BIOS fallback to `MFBOOT.BAK` and its emergency shell.
- `DIAG.SYS`, a diagnostics image of subtype 3 with tests of RAM, the SD card, video, audio, input, the timer, the RNG, the clock chip and the I/O expanders. `make sdimage` puts it on the card. A test reports OK only for what it measured: the memory test flushes the D-cache before each check, the SD test counts any write attempt and fails on a failed multi-block read even when every block reads alone, a failed expander attach fails, a PWM that fell back to the trace backend fails the audio test, a clean audio run on the trace backend reads ABSENT because no PWM was found, and a stopped run all is never OK. The timer test reports `window_missed`, the ticks missed inside its window. The video test fails on a pixel order or virtual offset that differs from the framebuffer in use. The timer test fails when the tick runs at a rate other than the one asked. The memory test fails when the boot info gives RAM past the mailbox's. The SD test fails on a CID of all zeros or all ones. The expander test fails when every register of a chip reads `0xff`. `docs/DIAG.md` lists what each test checks and what it only reports.
- GPIO buttons on the library's example pins. UP and DOWN repeat while held. The `input` marker adds `gpio buttons repeat live`.
- A maintenance screen, opened by `M`, BACK, the port's `maint` or `boot_flags` bit 1, with Verify entries, System, Configuration and Reboot. New markers `maint_open`, `maint_action`, `verify_entry`, `verify_done` and `maint_close`.
- `boot_flags` bit 1 is set when the user opened the maintenance screen, and kept when it arrived set.
- `docs/USER_MANUAL.md`.
- The maintenance request. After the mount the agent looks for `/ROBCO/MAINT.REQ`, reads its line, deletes it with `fs_unlink()` and prints `maint_req`. A request opens the maintenance screen with `why=request`, with the line and, after a failed delete, a notice. This delete is the only write the agent makes on the card.
- A button held at power-on does nothing on the screen a request or a received bit 1 opens at start. The screen drops the button events queued before it opened, and the repeats and release of a button held since then.
- `boot_flags` bit 3 for a request found this boot. Bit 1 is also set for a request and for any maintenance image the agent starts.
- The maintenance screen's Start the maintenance image, from the `MAINT` entry or `/ROBCO/MAINT.SYS`.
- QEMU tests that press GPIO buttons through RobCo-Core's `harness.pigpio`: the boot menu with UP, DOWN and SELECT, BACK and DOWN held at start, the all-lines-low guard, and two buttons in the `DIAG.SYS` input view.
- `MAINT.SYS`, the maintenance image of subtype 2, with check card, check images, view file, set clock, restore users and restart. It needs no login. Restore users is off unless `BOOT.CFG` has `[maint] restore_users = on`. The read-only tools run behind `DIAG.SYS`'s write guard and fail on any write. `make sdimage` puts it on the card in place of the test image. `docs/MAINT.md` describes it. Sizes, byte counts and block counts are printed whole past 4 GiB. A file system or clock error that could not tell whether a thing is there shows as an error with its code, never as missing: restore users refuses, and the start says when it could not read `[maint]`. Marker values with text from the card, such as `/ROBCO/My Image.SYS`, are encoded with `%XX` so a space can no longer split a marker, in `DIAG.SYS` too. A result marker whose keys do not fit ends with `keys_cut=1`, and an image that does not open carries its `fs_open()` code, in both images. A marker puts its short keys first and its text from the card last, so a 255-byte name can no longer push `rc` or `fs_rc` out of `sd_image` or `image`. The agent and `DIAG.SYS` mount one file system volume.
- `MAINT.SYS` shows `boot_flags` bits 1 and 3 as facts on its status row: `Started by a request.` or `Maintenance asked.`. It acts on neither.
- `MAINT.SYS` drops the button events queued before its menu shows, and the repeats and release of a button held since then, with the agent's start screen rule, now shared in `src/startkeys.c`. A button held at power-on through the agent runs no tool in the image.
- QEMU tests of the whole road with the real `MAINT.SYS`: a request, the agent's screen, the image, its restart and a normal next boot, and restore users through the chain.
- `docs/TESTING.md` records the first run on a board: a Raspberry Pi Zero W on 2026-11-27, at `f7fcc2e`, with a serial line and no screen. The Boot agent row's markers came. Wires touched by hand on DOWN, UP and SELECT moved the bar and booted UOS. Maintenance and Diagnostics have not run on a board.
- `docs/TESTING.md` records the second run on a board: a Raspberry Pi Zero W on 2026-11-28, at `d32fb54`, with a monitor. A person saw the menu on the screen. Run all of `DIAG.SYS` ended with `ok=6 fail=0 absent=2 skipped=1`. `MAINT.SYS` ran check card, check images, view file, set clock and restart. A maintenance request and the agent's maintenance screen have not run on a board.
- A keyboard test in `DIAG.SYS`. The key `0` starts it. It draws the key matrix with the legend of each key and marks each key down now with `*` and each key that went down and came up with `+`, the modifiers and `LOCK` too, through a tap before the keymap. A count line shows the keys seen, the lock and stray positions. `ESC` pressed twice within 1 s leaves, as do the input view's exits from other sources and 20 s idle. With no chip the result is ABSENT. Any other failed setup, a bus error for example, gives FAILED with the attach result, `Setup error -42.` for example, and the result marker carries `attach`. With a chip it is OK only when all 65 keys were seen and no position without a key sent anything, else FAILED. Run all skips it. The menu has twelve rows, the help row says `0-9`, and the four menu golden pictures change. `DIAG.SYS` is 127072 bytes from one build. QEMU has no model of the chip, and nothing of it ran on hardware.

### Changed

- RobCo-Core moves to `99a7d1a`, the commit of its 0.1.0. It changes docs, tools and tests of the library, and no code here.

- RobCo-Core moves to `5ea3890`. Its boot info block is version 1 and its `BOOT` images carry ABI major 1. Both were 2. The agent, `MAINT.SYS` and `DIAG.SYS` are sealed with major 1, and the agent asks major 1 of the image it loads. An image built with an earlier library says major 2 and is refused with `E07`, and the first stage must be built on the same library as the agent. No field of the boot info block moves, and no screen changes. It also brings data items, `ROBCO78` subtypes 2 to 5, with `rimg_data()` and `rimg.py data`, ABI major 1 for `ROM1` and `ROBCO78` images, the card commands `robco card check` and `robco card boot`, and spec text, which change nothing here. The image list of `DIAG.SYS` validates a file with no slot, so it now also accepts a data item.
- RobCo-Core moved to `c8d94a0`. It brings a driver for the TCA8418 keypad scanner, the terminal's keyboard layout and an input backend, `input_kbd_start()`, plus ABI major 2 for `ROM1` and `ROBCO78` images and spec text, which change nothing here. The agent, `MAINT.SYS` and `DIAG.SYS` now start the I2C bus and the matrix keyboard after the maintenance port and print one `keyboard` marker, `result rc attach i2c ms`. They always look for the chip, with no `BOOT.CFG` key, and go on when it does not answer. Named keys repeat after 500 ms, then every 150 ms, and a held character key types one character. BACK and ESC of the keyboard stop the countdown and do not open the maintenance screen. `M` does. With the keyboard found, the eleven rows that name UP/DOWN, LEFT/RIGHT or ENTER name `ALT+I/K`, `ALT+J/L` and `RETURN`, through `src/kbdtext.c`. The input view of `DIAG.SYS` names the source `kbd`. `MAINT.SYS` and `DIAG.SYS` print their `i2c` marker at the start now, before `keyboard`. It also brings a console brightness level and spec text for two knobs, which change nothing here, and a doc link check that also reads section links. The agent is 97116 bytes and `MAINT.SYS` 110640, from one build. In QEMU the keyboard is always absent, and nothing of it ran on hardware.
- `make check-pins`, and so `make test-host` in CI, now runs RobCo-Core's `make check-workflows` on `.github/workflows/`.
- RobCo-Core moved to `dc51599`. Its input library gains a switch event, four dials, the key codes `light` and `power`, a backend for buttons and a switch on a port expander, and the key value `INPUT_LOST` for a key whose source was lost. Its script channel takes `switch <i> <pos>` and `dial <i> <n>`. The input view of the diagnostics names the two new keys, shows a switch event and names a lost key. The menus of the diagnostics and of the maintenance image act on a press and a repeat only. The stuck-line guard of the diagnostics now also needs both dial lines low. The agent reads the same six buttons as before.
- RobCo-Core moved to `9f45fcc`. Its RNG driver waits for a word by time, up to 3 s on the system timer, where it gave up after a million status reads. The `rng` test of the diagnostics can now wait for a real generator to warm up. Its audio driver changes its gain without a jump. The images of the agent and of the diagnostics change, the maintenance image does not.
- RobCo-Core moved to `300e5a3`. It brings the workflow guard `make check-workflows` and a harness that removes a passing test's temp folder; the agent's image, tests and goldens do not change.
- RobCo-Core moved to `c8220b2`.
- RobCo-Core is pinned at `25f36d8`. Its harness parks the spare cores of QEMU's raspi3b, and its host warning check compiles at CI's flags.
- The host timing skip limit is RobCo-Core's, per board. `tests/timing_skips.py` is gone. `--timing-skips-max` now counts per board.
- After a trusted handoff the stage adopts the screen with `fb_adopt()` and `console_adopt()`. It falls back to `fb_init()` and `console_init()`. The `screen` marker adds `path`, `adopt_fb` and `adopt_console`.
- The menu writes every one of its rows in full, and only its own rows.
- `BOOT.CFG` is read with `ini_parse_sections()` and follows the rules of BOOT_PROTOCOL.md: one result per entry header, names of letters, digits, `_` and `-`, 8.3 paths stored in upper case, printable `cmdline` only, last value wins. The `config` marker adds `nopath`.
- The subtype check runs before the ABI and CRC steps.
- `BOOT.CFG` skips `[maint]` without a count. Its keys counted as `unknown` before.
- The maintenance screen has no rule row under its title, to fit six actions in 18 rows.

### Fixed

- The port order tests of the agent's maintenance screen no longer depend on host speed.
- The three port order tests of the diagnostics image no longer depend on host speed.
- Check card and the memory test end on 100% after a good run. A rate limit dropped the last progress lines, so a run seen on a board finished well and kept `Working: 79%` on the screen.
- The maintenance image's tests now wait on the serial console for a marker before they read it. `test_yes` failed once on a loaded CI host because it read the console after a port reply.
- Sections without a path no longer take menu slots. Eight of them followed by a valid ninth used to give the default menu.
- An image with a wrong subtype and a wrong CRC reported `crc`. It now reports `bounds`.
- Verify entries could not mount the card again after it was pulled out once. Verify entries and each boot now mount the card in the slot, and recover after any failure.
- A trusted console grid with too few rows for the menu put every menu row on the last row. A grid below 80 by 18 now gets a fresh screen, and the `screen` marker adds `grid`.
- The port's `maint` sent after a key in one write could be answered `ok` and skipped, then open the screen after a failed load. The request now waits in the input queue behind earlier keys. A boot chosen first drops it with the new `maint_drop` marker.
- The diagnostics image's `diag` on the port no longer runs after a test that a key started ahead of it. The request now waits in the input queue behind earlier keys, as `maint` does. A key run or a reboot that comes first drops it with the new `diag_drop` marker.
- The System screen's RobCo-Core line now shows the commit checked out in `external/robco-core`, not the CI workflow pin, so a build on another library commit shows that commit. The pin stays as the fallback when git cannot read the folder.
- The start wait for the GPIO guard no longer drops an event. A button held at power-on now reaches the menu, so a held BACK opens the maintenance screen.

### Removed

- The pixel read-back of the earlier screen, `src/screen.c`, and its host tests.

- The prototype: its sources, payloads, tools, configuration files and documents.
