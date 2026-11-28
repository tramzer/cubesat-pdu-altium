# Fabrication and assembly, revision A

Use the files in gerbers/ for one rectangular board. The profile centerline is 90.00 × 90.00 mm. All coordinates are metric, viewed through the board from the component side. Gerbers, drills and the SMT placement CSV share a lower-left origin. The IPC-D-356 file includes its own coordinate convention and is supplied for electrical test.

| Layer, top to bottom | File extension | Construction |
|---|---|---|
| Top legend / mask / paste | .gto / .gts / .gtp | White legend, green mask, top stencil |
| L1 | .gtl | 35 µm finished copper, power and components |
| L2 | .g1 | 35 µm GND reference plane |
| L3 | .g2 | 35 µm GND with auxiliary 3.3 V distribution |
| L4 | .gbl | 35 µm power and signal copper |
| Bottom mask | .gbs | Green mask |
| Routed outline | .gm1 | Mill on the profile centerline |
| Plated / unplated drills | *-PTH.drl / *-NPTH.drl | Separate metric Excellon drill programs |

Specify FR-4, Tg ≥150 °C, nominal 1.60 mm finished thickness ±10%, and ENIG. Nominal dielectric distances from top to bottom are 0.18 / 1.10 / 0.18 mm. Use the fabricator's equivalent buildup within finished thickness tolerance. The minimum conductor width is 0.15 mm with 0.20 mm clearance. Through-via drills are 0.30 mm finished. Holes at the four corners are unplated 3.20 mm. Specify ±0.10 mm finished-hole tolerance and ±0.15 mm routed-outline tolerance. Ask the fabricator to electrically test the bare PCB. A bottom stencil and bottom legend are unnecessary for this top-populated assembly.

Start with a 100–125 µm top stencil. U3's exposed-pad window is divided into four paste apertures. Inspect pin 1 and solder bridging on U3 and U5. Include panel fiducials/rails if required by the pick-and-place line. The connector family is JST XH at 2.50 mm pitch: XHP-2 mates to J1–J3, XHP-8 mates to J4. Select crimp contacts for the wire gauge. Mechanical retention and harness clearance depend on the spacecraft integration design.

The BOM gives each manufacturer order code and quantity. SMT-placement.csv contains the 51 SMT parts, top view, counterclockwise positive. Fit J1–J5 through-hole using the printed assembly map and verify pin 1 at the square land. The assembled STEP includes generic body models for mechanical interference checks. U3 and Y1 use package-envelope equivalents. Check connector mating height and latch access with actual harnesses before a stack fit check. [Printable drawings](../docs/PDU-A-drawings.pdf)

To regenerate the plots after an edit, repour both ground polygons and save the native PcbDoc in Altium. The supplied CAM script reads that board's stored copper. Keep regenerated CAM in a separate build directory while reviewing the new release. [CAM script](../tools/export_cam.py)
