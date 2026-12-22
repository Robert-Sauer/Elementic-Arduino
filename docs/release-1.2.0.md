# Elementic 1.2.0: explicit pin assignment

22 December 2026. Package and runtime version 1.2.0. Explicit pin assignment
is opt-in through wire V3; existing V1/V2 builds retain legacy pin semantics.
The separately prepared A1 1.1.5 candidate remains independent of this release.

## Opt in per Build Configuration

Add both build flags after installing the matching Android candidate:

    -DELEMENTIC_PIN_ASSIGNMENT_VERSION=1
    -DELEMENTIC_WIRE_PROTOCOL_VERSION=3

Pin Library 1.2.0 for reproducible builds. The coordinated Website generator
changes distinguish null (no pin) and integer 0 (GPIO0),
and emit two-argument checked setters. Historical V1/V2 projects keep zero unassigned.

    elementicSetOutputPin(1, 0);  // real GPIO0, only on a permitted target
    elementicSetRelayPin(1, ELEMENTIC_PIN_NONE); // independent optional relay
    elementicSetInputPin(1, ELEMENTIC_PIN_NONE); // pinless input

255 is reserved for unassigned, and 0–254 are physical identifiers subject to
board validation. No pin-enabled boolean, bitmap or validity byte remains. The
existing arrays are the source of truth; manual code can assign them directly,
but checked setters are recommended. Check their return values. GPIO0 is allowed on ESP32/RP2040 runtime targets, rejected on AVR (Serial
RX) and unknown families. Every assigned pin must pass target bounds before a
byte conversion. Board-specific reservations and electrical wiring still apply.

A2 pin setup preserves an active ESP32 PWM driver when other pin roles are edited.
Newly assigned relays immediately reflect the current shared-channel state,
including when every channel is already at a stable value.

The serial receiver retains later commands and partial frames from the same
USB-UART read. This prevents back-to-back Signal duration writes from losing
the high byte and silently shortening the configured pulse.

Signal countdowns now use unsigned 16-bit ticks, including the full 655.35-second
range on AVR. One 32-bit timestamp per channel measures elapsed 10 ms ticks;
overdue scheduler callbacks cannot consume a newly started pulse. A one-tick
pulse stays active for 10 ms, and zero duration completes without an active pulse.
Deleting a channel moves its timer state; reload/reset clears all timer slots.
The two duration bytes and persistence layout are unchanged.

Signal duration is 0..65535 ticks of 10 ms (maximum 655.35 seconds). Duration edits
take effect on the next value transition. Existing trigger semantics remain:
writing the same active value does not retrigger, and changing the value to zero
while active starts another configured interval; it is not a cancel command.

## Persistence and migration

V3 reports configuration schema 2, storage schema 3 and assignment ABI1. ECF3
keeps two-byte pin fields (ff00=no pin; 0000=GPIO0) and uses two half-region slots and commits the inactive copy last. Initial durable
rollout is AVR byte EEPROM and the inspected ESP32 NVS-backed EEPROM adapter.
RP2040/ESP8266/STM32 emulation may erase a shared sector: A2 saves explicitly fail
until a validated durable adapter exists. This does not disable their legacy
V1/V2 behavior or compiled-default operation.

ECF2 can be read with zero kept unassigned. No automatic boot migration occurs.
An explicit Save migrates only if the new image fits one half and does not overlap
the active old image. Insufficient capacity/full-slot overlap/raw V1 require
export, explicit recovery/reset outside this automatic path and owner testing.
Factory reset cannot bypass that refusal. The provisioning region is not erased.
Large configurations may need to stay on V2 or use a future larger safe backend.

The current ESP32 setup opens 2,048 bytes of EEPROM emulation. After reserving
106 provisioning bytes, each A2 slot holds 971 bytes including its 32-byte header
and commit byte (938 payload bytes). A 987-byte V2 image therefore overlaps the
other slot and is refused, even if the new draft has been shortened. Before
upgrading, shorten and explicitly Save that configuration under V2, then verify
the saved image fits one half. Preserve the original firmware/settings backup.
Do not resize the EEPROM adapter blindly: the provisioning records live at its
end. A board catalogue's nominal EEPROM figure is not the configured adapter size.

Before upgrade export settings and preserve the matching working firmware. Before
downgrade remove/remap GPIO0 or restore the pre-upgrade image/settings; old firmware
cannot represent a real GPIO0. Never reinterpret saved zero or silently convert
ECF3 back to ECF2. Copies inside one flash sector alone are not power-loss safety.

## Validation and release boundary

Current host validation: 90 checks, including 28 timer/type checks for both pin
assignment modes, duration boundaries, clock wrap, scheduler backlog and lifecycle.
Legacy assigned-output trace remains 1079168340. Storage fault injection and
shared V2/V3 golden frames also pass. Compile-only fixture:
test/fixtures/pin_assignment (Mega V3, ESP32-C6 V3, Mega V2, reduced-capacity Uno V1).
No fixture upload is executed automatically. Uno has little SRAM headroom and
the compile fixture is not production certification.

On 22 December the final ESP32-C6 image passed an acknowledged, batched-byte
30-second serial test (30.015 seconds). The owner then manually triggered the
Signal through Android and measured GPIO0 at 3.276 V for exactly 30 seconds.
The final repetition did not include an idle-voltage reading. Earlier GPIO0
PWM, relay, input, unassigned-role, independent-relay and save/reload/cold-start
tests passed. The saved configuration and complete 20 KB NVS were byte-identical
after the serial test; no temporary test configuration was saved.

The phone active-deletion smoke and final saved Reload passed. The final firmware
also passed an owner power cycle without Reset in the retained Android process.
A separate interrupted-transaction cleanup defect was reproduced in Android and
corrected in two app files. The matching test app passes 237 JVM tests (one skip),
including eight new V2/V3 session cases, and two same-process serial reconnects.
Its physical cold-start follow-up also passed without Reset in the same app
process, with zero decode errors and saved G128 retained. This does not establish
that every historical connection failure had that cause.

Factory reset was not executed on the owner's saved board. AVR phone rejection
has no suitable exposed-GPIO0 board witness; source/compile checks passed. Android
timer edit ordering and Website range normalization remain separate open findings
in the central timer audit. Website production smoke is a later coordinated
rollout gate, after Library publication and authorized deployment. These limits
must not be reported as passed or as fixes in the Library.

The release covers the Library. The matching Android test app contains the
separate session cleanup fix; this note does not announce a Play or Website
deployment. See the central Docs CR-0005 A2 readiness/test plan for coordinated
rollout order and the remaining cross-component findings.
