# CR-0005 A1 ? Unassigned channel pin safety

20 December 2026. **Local source fix, not released.** The owner assigned 1.1.5;
package and runtime metadata now agree. No tag, Registry upload or production
EEPROM migration was made. A later authorised two-board disposable hardware run
now closes A-04; see the acceptance section below.
The framework Docs repository has the complete A1 execution/review record.

`src/output.cpp` now guards the two PWM and five Signal digital/PWM writes with
`OutputPin[i] != 0`. Keep the logical ramp/countdown/reset/feedback outside the
guard. Input and relay guards already existed and are unchanged. Dedicated
peripheral pins and user-written Arduino calls are not globally filtered.
Current zero-as-unassigned formats remain valid; real GPIO0 assignment belongs
to separately reviewed A2, not this compatible fix.

## Automated source tests

```text
node test/host/test_pin_io.mjs
python -m unittest discover -s test/host -p test_stage_f_contracts.py
python -m unittest discover -s test/host -p test_released_fixtures.py
```

The Node runner compiles the actual input/output translation units into a
freestanding WebAssembly module, replacing only Arduino calls/globals/feedback
with test doubles. Node 22+ and an existing Clang with wasm-ld are required;
set `ELEMENTIC_CXX` to its executable if not found. On Windows the runner can
reuse a locally installed Android NDK toolchain with wasm-ld. It installs nothing.
The test binary stays in a task-specific temporary directory for inspection.

Optional `--source-root=<baseline-root>` compiles those original `src/input.cpp`
and `src/output.cpp` with the same fixture, allowing a real before/after check.
Ten source scenarios pass after the fix; five unassigned-pin cases fail against
the original. Assigned PWM/Signal I/O/feedback trace checksum stays 1079168340.
The six Stage F and five released-fixture Python tests also pass. No board,
real MQTT transport, reset or EEPROM operation is performed by these tests.

## Compile and size fixture

```text
pio run -d test/compile/pin-safety -e uno_offline -e mega_offline -e esp8266_offline -e mega_v2 -e bluepill_offline
```

All five builds pass with the existing toolchains. Separate before/after build
directories preserve baseline binaries; do not overwrite an installed image.

| Reduced-capacity fixture | Flash before ? after | Static RAM before ? after |
|---|---:|---:|
| Uno V1 offline | 25,342 ? 25,374 B | 1,804 ? 1,804 B |
| Mega V1 offline | 26,610 ? 26,642 B | 1,804 ? 1,804 B |
| ESP8266 NodeMCU V1 offline | 291,259 ? 291,275 B | 32,572 ? 32,572 B |

Additional patched-only checks: Mega V2 32,058 B flash / 1,898 B RAM; Blue Pill
V2 USB CDC 46,868 B flash / 8,184 B RAM. These are compile measurements, not
general hardware certification. Uno's minimal hard-off fixture has little stack
headroom and says nothing about normal/default network builds fitting.

## Remaining acceptance and rollback

A-04 PASS on 20 December 2026: ATmega2560/Controllino and ESP32-C6 both passed
verified upload, durable save, RAM mutation/reload, actual MCU reboot with saved
settings, and network-disabled pinless PWM/Signal logical execution. Both saved
snapshots contain 35 records and hash to
`6e9814cc597286cafcfca1860a9f8cf094328d45704da803051fb34259725630`.
The framework Docs record `docs/testing/CR-0005-A04-hardware-2026-12-20.md`
retains fixture, artifact hashes and exact limits. USB power was retained; no
cold power-cycle or electrical trace is claimed. The owner explicitly allowed
flashing both and discarding their settings. Reflash normal firmware afterward.
A1 acceptance is complete for this scope; release review/publication remains open.
A2's capability/representation/migration contract and actual GPIO0 remain open.

The source patch is isolated to output.cpp and can be reversed independently of
tests; no database/reset/reverse EEPROM migration is necessary. A rollback to
the original 1.1.4 source restores the known unsafe pin-zero writes: avoid affected
pinless PWM/Signal configurations on that image. No broad reset or wipe is part
of rollback. Version 1.1.5 is assigned, but publication remains a separate action
after release review. See [release preparation](release-1.1.5.md).
