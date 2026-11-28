# Release checks

Revision A was checked on 27 November 2026. These are CAD, calculation and software checks; no assembled hardware was available.

| Check | Result | Evidence |
|---|---|---|
| Native Altium project validation | Compile successful, no errors found; one physical schematic, 56 components | [Altium message and schematic](altium-compile.jpg) |
| Native Altium PCB | Opened in Altium Designer Professional 26.11.1, with saved ground fills and 56 embedded STEP component bodies | [Native 3D view](altium-3d-top.jpg), [isometric view](altium-3d-isometric.jpg) |
| Reusable footprint library | 18 footprint types, each with one embedded STEP body; model origins and source hashes checked | [Model audit](model-audit.csv) |
| Schematic to PCB nets | All 183 physical pins match; unused pins are deliberately unconnected | [Pin audit](pin-net-audit.csv), [compiled nets](Altium-compiled-nets.txt) |
| Independent PCB check | KiCad 9.0.7 import of the saved native PCB: zero geometry violations and zero unrouted connections | [Complete report](CAM-DRC.json) |
| Library warnings | 56 library-lookup warnings in the independent checker; the Altium PcbLib is not a registered KiCad footprint library | Same complete report; the warnings were retained |
| CAM regeneration | Nine Gerbers and two drill files regenerated from the saved final native board; routing and ground fills updated | [Comparison](CAM-comparison.txt), [layout review](layout-completion.md) |
| Firmware build | ATmega328P, 8 MHz; avr-gcc 7.3.0, warnings treated as errors; 2,630 flash bytes, 128 static RAM bytes | [Build and protocol results](firmware-results.txt) |
| Protocol checks | CRC reference vector, signed sensor conversion, C-to-Python frame decoding and rejection of corrupted frames passed | Same build and protocol results |
| Drawings | Six PDF pages rendered and visually inspected: four schematic panels, assembly map and fabrication drawing | [Drawing set](../docs/PDU-A-drawings.pdf) |
| ±2% rail budget | Calculated corners fall within the target, including explicit line/load, return and ripple allocations | [Calculation and assumptions](../docs/electrical-design.md) |

The independent PCB check uses the stored copper filled and saved in Altium. The importer assigns a generic 0.50 mm polygon clearance; the CAM script restores the native 0.20 mm rule for its check without refilling or changing those polygons. It exports Gerber X2, metric Excellon and IPC-D-356 from that same imported board. The Gerber job records the specified 90 mm outline and 1.60 mm buildup. Native Altium files remain the editable design source. [Regeneration script](../tools/export_cam.py)

Altium validation and an independent connectivity/geometry check do not establish regulator stability, thermal performance or in-orbit reliability. Measure both rail means and ripple peaks at the connector across input, load and temperature; the 3.3 V error margin is particularly small. Check startup on a solar-array emulator, load transients, simultaneous I²C/SPI timing, ten samples per second, sensor faults and brownout recovery. The acceptance matrix also covers source protection and PCB integration. [Bench acceptance procedure](../docs/bring-up.md)

Flight release requires the mission's mechanical/interface review, power budget and array I–V characterization, battery/MPPT and inhibits where applicable, fault-containment review and radiation/environmental qualification. No flight qualification or completed bench test is claimed by this archive.

SHA256SUMS.txt at the repository root records the released file bytes. Recompute checks and manufacturing outputs after editing the hardware or firmware; the supplied hashes and reports describe this revision only.
