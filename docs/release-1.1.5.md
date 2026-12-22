# Elementic 1.1.5: unassigned output pin safety

Status: **unreleased**. Version assigned by the owner on 20 December 2026.
The isolated A1 staging package declares 1.1.5 in both package and runtime metadata.
The active A2 development tree now declares 1.2.0; never label it as this patch release.
No release date, Git tag, GitHub release or PlatformIO publication is claimed.

## Changes and compatibility

- Guard two PWM and five Signal physical writes when `OutputPin[i] == 0`.
- Preserve logical values, ramps, timers, completion feedback and assigned relays.
- Keep existing zero-as-unassigned behavior. This does not enable real GPIO0.
- No wire, EEPROM/storage, generated-code or capability schema changes.
- A2's assignment representation and migration remain outside this patch.

Existing firmware must be rebuilt and separately flashed to receive the fix.
For local testing, use the repository source; `robertsauer/Elementic@1.1.5`
must not be treated as available until Registry publication is verified.

## Validation and release gate

See [A1 evidence, build commands and rollback](CR-0005-A1-pin-safety.md).
The A1 source tests and five target builds passed before version assignment.
A-04 now passes on the owner's ATmega2560/Controllino and ESP32-C6: verified
uploads, durable save, RAM reload, actual MCU restart, and network-disabled
pinless PWM/Signal execution. The owner authorised flashing both and explicitly
waived preservation of their settings. Both remain on disposable test firmware.
See the framework Docs record `docs/testing/CR-0005-A04-hardware-2026-12-20.md`.
This is not a cold power-cycle, electrical trace or all-storage-family claim.
A1 acceptance is complete for the documented scope; release review, commit/tag
and Registry publication remain separate. A2 is not implemented by this patch.

Preserve the immutable v1.1.4 release. Reverting to it reintroduces the known
pin-zero write defect for pinless PWM/Signal configurations. No settings wipe
or reverse storage migration is needed for this patch.
