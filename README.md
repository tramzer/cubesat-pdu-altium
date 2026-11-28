# CubeSat power distribution board

**PDU-A, revision A · 3U engineering model.** Two independent 500 kHz synchronous bucks supply the payload from a sunlit array. A local controller samples all three positive power paths and board temperature every 100 ms. A flight computer can read the latest complete frame over either I²C or SPI.

![Top assembly rendering](docs/board.png)

| Interface | Prototype design envelope |
|---|---|
| J1 solar input | 8–15 V at the board under load, 15 V maximum cold open-circuit voltage. Design the array or source emulator for at least 0.8 A at 8 V for simultaneous full load. |
| J2 output | 5.000 V nominal, 0–0.50 A external. Target at the connector is 4.900–5.100 V. |
| J3 output | 3.300 V nominal, 0–0.50 A external plus onboard electronics. Target at the connector is 3.234–3.366 V. |
| J4 telemetry | 3.3 V logic, I²C target 0x2A at up to 100 kHz or SPI mode 0 at up to 4 kHz continuous SCK |
| Mechanical | Custom 90 × 90 mm card, four 3.2 mm unplated holes on an 80 × 80 mm square. Check standoffs, harness height and stack interfaces against the spacecraft ICD. |
| Thermal envelope | Design budget assumes a 0–50 °C board environment and feedback resistors at 0–60 °C. |

## Open, fabricate and program

1. Open **hardware/PDU-A.PrjPcb** in Altium Designer. Both libraries and the routed four-layer board are local. Open **PDU-A.PcbDoc** and press **3** for the populated 3D view; **Numpad 0** selects an isometric view and **2** returns to routing. All 56 components have embedded STEP bodies, and all 18 footprint types in the PcbLib include their bodies. No external model installation is needed. The single schematic sheet has four functional panels. [Altium project](hardware/PDU-A.PrjPcb) · [3D and routing checks](verification/layout-completion.md)
2. For a bare-board quote, send the released Gerber/drill set and the fabrication specification. For assembly, add the BOM, top-side SMT placement CSV, stencil plot and drawings. The assembly and drill drawings share a lower-left datum viewed from above. [Fabrication specification](manufacturing/FABRICATION.md) · [Drawing set](docs/PDU-A-drawings.pdf)
3. Assemble and power up with current limiting. Flash **firmware/pdu.hex** through J5, set the clock fuses and run the rail and telemetry acceptance tests. [Firmware and bus protocol](firmware/README.md) · [Bring-up and acceptance](docs/bring-up.md)

## Repository contents

| Directory | Contents |
|---|---|
| hardware | Altium project, schematic, PCB, symbol and footprint libraries, assembled STEP model |
| manufacturing | Nine Gerber X2 plots, Gerber job, plated and unplated drills, IPC-D-356 electrical test netlist, BOM and SMT placement |
| firmware | AVR C source, build file, checked Intel HEX and native codec tests |
| tools | Linux flight-computer reader, regression check, rail-budget calculator and CAM regeneration script |
| docs | Printable drawings, power design and interface rationale, bring-up procedure, mechanical preview |
| verification | Pin-by-pin audit, CAD reports and build/test results |
| .github/workflows | Firmware build and telemetry protocol test for pushes and pull requests |

The regulator feedback network, connector return and ripple allocations give a calculated 4.9020–5.0982 V and 3.2351–3.3651 V. The remaining margin is small. Record connector voltages with a calibrated meter and scope across input, load and temperature before accepting the ±2% requirement. [Rail-budget derivation](docs/electrical-design.md)

Rev A is a direct-array ground-test prototype. Eclipse operation requires a separate energy-storage subsystem. Battery management, MPPT, spacecraft deployment inhibits and mission-specific fault isolation are external to this design. The release has CAD and firmware checks. Hardware measurements, radiation assessment, vibration and thermal-vacuum qualification remain open. [Verification status](verification/README.md)

## License

The original hardware design, firmware, utilities and documentation are released under the [MIT License](LICENSE). KiCad-derived library assets retain their upstream license and library exception. [Third-party attribution](THIRD_PARTY.md) · [Bundled library notices](LICENSES/README.md)

The GitHub Actions workflow builds the firmware and checks its frame protocol on pushes and pull requests. Release archives contain the source project and the fabrication package with SHA-256 checksums.
