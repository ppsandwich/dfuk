# Validation record and bench acceptance

## Software checks

The release is built with ESP-IDF 5.5.2 for ESP32-C3, DIO, 40 MHz, 4 MB flash. `npm test` covers firmware word encoding, request limits, query/reboot/DFU ordering, delays, persistence semantics, timer wrap, stable-detach rearming, source negotiation, TX completion, separate message IDs, duplicate packets, hard-reset recovery and adapter failure. Native C policy tests use simulated hardware and undefined-behaviour sanitisation.

Installer tests exercise real packaged binary hashes, invalid manifests, corrupt downloads, chip/flash mismatch, interrupted programming, MD5 verification and leaving the device in the bootloader. `npm run build` checks source/binary fingerprints, TypeScript and the production bundle. These checks do not exercise physical USB, CC signalling, analogue thresholds or actual flash memory.

Six headless Chromium tests cover desktop/mobile rendering, cancellation, unsupported browsers, unavailable releases, corrupt firmware and programming another board after a simulated successful installation. Desktop and mobile screenshots were inspected. The success-path UI test replaces the transport with a simulation; it is not evidence of a physical flash or DFU entry.

## Hardware status

| Check | Result |
| --- | --- |
| ESP-IDF target build and packaged binaries | Passed |
| Native firmware state/policy simulations | Passed |
| Installer automated tests and production build | Passed |
| Browser flashing a physical Spark Analyzer | Not performed |
| Electrical adapter prototype and protection | Not performed |
| PD trace with an actual Mac | Not performed |
| Automatic DFU enumeration on any Mac model | Not performed |
| Key-to-servicing-cable change while retaining DFU | Not performed |

## Bench procedure

1. Inspect the adapter schematic and continuity. Verify independent Spark power, isolated target VBUS, common ground, CC orientation, correct GPIO assignment and no accidental USB data connection to the target.
2. Use a current-limited bench supply, dummy load, voltage measurements and oscilloscope before using a Mac. Test 5 V output, load transients, overcurrent, reverse voltage, discharge and the hardware supervisor. Confirm target power stays off while the MCU boots, is reset, is unpowered, is reflashed or is disconnected from the adapter.
3. Verify ADAPTER_OK low with no adapter, invalid supply, target VBUS already high while disabled, switch faults and missing supervisor wiring. Confirm feedback changes settle within the firmware's 120 ms grace interval and that the hardware cuts faults independently.
4. Flash a Spark with the adapter removed. Capture chip/flash identification and per-image MD5 verification. Confirm the installer does not start the application. Unplug, connect the adapter, and capture USB console output through a properly isolated debug arrangement if needed. Do not attach a UART transmitter to SOURCE_EN.
5. Use a PD analyser and a known sink/dummy load. Check default Rp, both CC orientations, the 5 V / 500 mA PDO, ACCEPT/PS_RDY timing, rejection of excessive requests and role swaps, duplicate handling, hard/soft resets and disconnects. Verify SOP'' Debug framing separately.
6. Use a test Mac with saved work and external power as appropriate. Identify its DFU port from Apple's model-specific instructions. Capture the action query, supported reply, exactly one logical reboot request, delay and DFU request. Record Mac model, controller/firmware version, battery/power state, cable orientation and adapter revision.
7. Confirm DFU enumeration from a servicing Mac. Test removing the key and attaching the servicing cable. A black target screen or Apple VDM acknowledgement alone is insufficient evidence. Do not start a restore merely to verify DFU entry.
8. Test the latch: reset and power-cycle the key while attached and confirm no second reboot. Keep it powered, detach the target for less than 15 seconds and confirm it remains latched. Then detach for at least 15 seconds and confirm one new attempt on reconnect.
9. Test unsupported ports/devices, exhausted retries, I²C disconnection, NVS failure and lost adapter power. Document whether recovery needs correction plus key reset or a fresh flash.

Store measured results and traces before changing the manifest's validation label or claiming model compatibility. The current installer accepts only the development release label; changing it also requires updating its manifest validator and UI copy.
