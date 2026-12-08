# Protocol evidence and implementation

Research reviewed on 8 December 2026. DFUk contains an original, limited ESP-IDF implementation; it does not include Twocanoes executable code.

## Evidence

- [Asahi's USB-PD documentation](https://asahilinux.org/docs/hw/soc/usb-pd/) describes Apple debug VDMs, source-role operation and action-list responses. The DFP uses SOP'' Debug; the reverse channel can use SOP' Debug. Action-list shorts are high-first, zero-terminated. Replies OR the command with `0x40`.
- [ACE Controller Secrets](https://rickmark.me/blog/ace-controller-secrets/) provides the underlying controller research and action meanings.
- [MacStadium's vdmtool fork](https://github.com/macstadium/pikvm-dfu-vdmtool/tree/918cbc792e9152037a191975ad60080588e64d1f) provides a concrete FUSB302 implementation. Its `pdmicro` code emits the reboot and DFU payloads used here. PHY register sequencing was informed by this MIT-licensed driver; see the notices.
- [Spark Analyzer source](https://github.com/tooyipjee/Spark-Analyzer/tree/6c1ece38d5a90ee15790d4acc57cb805c98adf23) establishes SDA GPIO1, SCL GPIO0, load enable GPIO3, IRQ GPIO10, SET GPIO9 and ESP32-C3/4 MB hardware. DFUk polls the PHY; GPIO10 is not required by its driver.
- Static analysis of [DFU Blaster Pro 5.1 build 3621](https://twocanoes-software-updates.s3.amazonaws.com/DFU_Blaster_Pro_Build-3621_Version-5.1.dmg) independently found the same reboot/DFU words and a delay between them. Its host-side implementation uses AppleHPM/AppleHPMLib operations (`LOCK`, `DBMa`, `VDMs`). DMG SHA-256: `f0e3347d219589bd248917cd02a55beb3bbc78de8650927ea642e4be8a89093f`. This is static evidence, not a test of DFUk hardware.

## Sequence

| Step | Words / condition |
| --- | --- |
| Establish power | Source/DFP; fixed 5 V, 500 mA PDO; ACCEPT then PS_RDY after the source transition interval |
| Query actions | `05ac8010`, transmitted as SOP'' Debug |
| Check response | `05ac8050`, containing both `0105` and `0106` before the zero terminator |
| Persist attempt | Commit `spent=1` in NVS; abort if commit fails |
| Reboot | `05ac8012 00000105 80000000` |
| Wait | At least 2 seconds; allow a bounded contract/CC recovery |
| Request DFU | `05ac8012 00000106 80010000` |

The state machine waits five seconds after boot, tries the query at most twice, and bounds the reboot-to-DFU window to twelve seconds. The FUSB302 performs up to three physical-layer retransmissions of a packet with the same message ID. These are distinct from sending a second application-level reboot request. SOP and debug transmission IDs are separate. RX duplicates are ignored per channel. Role swaps are rejected. Unknown structured identity requests receive NAK; DFUk does not advertise itself as an Apple product.

No action `0x606` USB mux command is sent: the key only requests reboot and DFU entry. This is not a USB host, servicing Mac or restore tool.

## State and observations

USB Serial/JTAG logs report `waiting`, `negotiating`, `probing`, `rebooting`, `dfu_sent`, `acknowledged`, `unverified`, `unsupported`, `latched` or `fault`.

`acknowledged` means an Apple action response arrived after the DFU request. The response format does not reliably correlate to a unique reboot/DFU request; it may be delayed. It is **not** proof that the Mac entered DFU. `unverified` means the bounded response window elapsed. Both retain the attempted latch. The browser's installation success concerns the Spark's flash contents only.

Hardware behaviour, timing across Mac generations, re-enumeration and persistence through a cable change require measurement. See [validation.md](validation.md). This firmware is a deliberately small development PD policy, not a USB-IF-certified general-purpose source stack.
