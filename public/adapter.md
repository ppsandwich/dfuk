# DFUk controlled source interface, revision 1

This specifies the hardware interface used by the included firmware. It supports an external source adapter or an equivalent board modification. **No adapter PCB, component selection or physical wiring has been validated in this project.** Complete the bench procedure before connecting a Mac.

## Why it is needed

The [Spark Analyzer schematic and firmware](https://github.com/tooyipjee/Spark-Analyzer/tree/6c1ece38d5a90ee15790d4acc57cb805c98adf23) show an ESP32-C3, FUSB302 on I²C and a USB-C VBUS-fed regulator. GPIO3 switches the screw-terminal output. It does not independently switch power onto USB-C VBUS. Sending the documented Apple debug messages while acting as a source therefore requires a different power path.

The external adapter must separate the board's own power from the target's switched power. A passive Y cable, a charger inserted in parallel, or feeding 5 V backwards through the stock output is not this interface.

## Connections

```text
                         regulated external 5 V
                              │          │
                   board supply          protected source switch
                              │          │
                    Spark-side VBUS      target-side VBUS
                              ╳          │
                    NO direct VBUS connection

Spark FUSB302 CC1 / CC2 ── verified CC routing ── target DFU port
Spark GND ────────────────────────────────────── common GND
Spark GPIO20 (U0RXD) ─── SOURCE_EN ────────────── switch control
Spark GPIO21 (U0TXD) ◀── 4.7 kΩ ── ADAPTER_OK ─── hardware supervisor
```

| Signal | Contract |
| --- | --- |
| Board power | Independently regulated 5 V into the isolated Spark-side VBUS path. It remains present when the Mac disconnects or reboots. |
| Target VBUS | Protected 5 V source, rated for at least 500 mA, with a hardware current limit, reverse-current blocking, overvoltage protection and controlled discharge. It must never connect the external supply to a pre-existing target source. |
| SOURCE_EN | Spark GPIO20, header U0RXD, 3.3 V active high. Fit an external pull-down (for example 10 kΩ). Low, floating or reset means target supply off. |
| ADAPTER_OK | Spark GPIO21, header U0TXD, a 3.3 V logic signal. Drive through a 4.7 kΩ series resistor; firmware enables a pull-down. Do not apply 5 V here. |
| CC1 / CC2 | Connect Spark's PHY to the target CC channel through properly engineered USB-C routing. Do not attach a second active PD controller or add sink Rd resistors on this channel. Verify orientation end to end. |
| Data pins | Keep target USB data separate from the Spark's native USB programming interface. This revision has no servicing data pass-through. |
| Ground | Common signal/power return between supply, Spark, supervisor and target. |
| GPIO3 / screw terminals | GPIO3 stays low. Leave the terminals unloaded; they are not the target source path. |

GPIO20 is UART0 **RX**, avoiding source-enable pulses from ROM UART output. GPIO21 is UART0 **TX** before the application configures it as input. The series resistor limits contention during that interval; the supervisor output must tolerate it. Application logging uses USB Serial/JTAG, not UART0. Do not connect an external UART transmitter to GPIO20 while operating the adapter.

An external adapter needs header wires as well as USB-C routing. A modification on the Spark PCB may implement those connections internally, but must preserve the programming path and isolate target VBUS from the board's supply. No unverified trace-cut locations are prescribed here.

## Required supervisor behaviour

ADAPTER_OK is an electrical interlock, not a board-identification strap. It must be low if the adapter is absent, the independent supply is invalid or the protected switch reports a fault. Otherwise:

| SOURCE_EN | ADAPTER_OK may be high only when |
| --- | --- |
| Low | Target VBUS is below 0.8 V, the switch is off, supply is valid and no fault is latched. |
| High | Protected target VBUS is within the adapter's validated 5 V operating window and no fault is latched. |

The switch/supervisor must inhibit initial turn-on into an already powered target, independently of firmware. It must cut power on overcurrent, overvoltage or reverse current without waiting for the ESP32. Validate the 5 V operating window and current-limit tolerances against the components and USB specification before manufacture.

Firmware allows **120 ms** after an enable transition for feedback to settle. Design turn-on and discharge to finish within 100 ms. After that grace interval, low feedback latches a firmware fault and disables the source. Hardware protection remains active during the grace interval. Do not tie ADAPTER_OK permanently high.

Spark's onboard FUSB302 VBUS input sees the independently powered board-side VBUS in this topology. It therefore **cannot measure target VBUS**. The supervisor must sense the target side directly. The stock current sensor likewise is not a substitute for the adapter's current protection.

## Firmware behaviour relevant to hardware

- Source only: default-current Rp, one fixed 5 V / 500 mA PDO; no higher voltage and no power/data-role swaps.
- CC attachment is debounced before source enable; detach switches VBUS off. Both cable orientations are handled by the PHY selection logic.
- Hard-reset recovery cuts power and waits 750 ms, then checks CC and the interlock before restoring it. Repeated hard resets are bounded.
- Loss of interlock, I²C faults, failed critical PD transmissions or watchdog resets do not initiate a new automatic reboot attempt.
- The persistent attempted latch survives loss of board power. Fifteen seconds of continuous target detachment, with the board powered and healthy, clears it.
- An unmodified board without valid feedback remains inert. For flashing, remove the adapter and target completely and connect the stock USB programming interface directly.

Follow [validation.md](validation.md). USB-C plug/receptacle and cable orientation routing requires an actual schematic review; merely joining same-named connector pins is not a complete adapter design.
