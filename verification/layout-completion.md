# Native 3D and routing completion

Checked 27 November 2026 in Altium Designer Professional 26.11.1 and independently through KiCad 9.0.7. This replaces the earlier bare-board native 3D view.

## Native assembly

The PcbDoc contains 56 component bodies, each with an embedded STEP model. The PcbLib contains 18 footprint types, each with an embedded body. Embedded bytes match the original library STEP files by SHA-256. The saved native board was imported again to check one model per component, zero local XYZ displacement, component rotation, and all component positions. The populated board was inspected in Altium from above and in isometric view. [Model audit](model-audit.csv) · [Top 3D view](altium-3d-top.jpg) · [Isometric 3D view](altium-3d-isometric.jpg)

Physical top and bottom soldermask layers are included in the native stack, with 10 µm representative coating thickness. The copper/dielectric buildup remains 1.60 mm; the fabrication specification remains nominal 1.60 mm finished board within its stated tolerance. Package bodies are representative, with envelope equivalents for U3 and Y1. Actual harness and enclosure clearance still require an integration check.

Open PDU-A.PcbDoc, press **3**, and use **Numpad 0** for isometric viewing. If bodies were hidden by a previous Altium preference, enable **Show 3D Bodies** in View Configuration. Press **2** for routing. [Altium 3D view documentation](https://www.altium.com/documentation/altium-designer/pcb/3d-view)

## Routing changes

| Item | Completed change |
|---|---|
| 3.3 V auxiliary feed | Replaced the approximately 106 mm perimeter run with a 47.6 mm, 0.60 mm wide L3 feed to the existing MCU supply via. J5 remains supplied from the local branch. |
| Sense and power separation | Removed the redundant thin MCU feed originating at the R25 connector-sense pickup; MCU power now arrives through the shorter distribution feed. |
| 5 V positive feedback sense | Shortened K5 from 53.2 mm to 35.4 mm. Most of the route is on L3, separated from top-layer switching copper by the L2 ground plane. |
| Divider returns | Added a short ground connection and a ground via beside R17 and R28. |
| FB entries | Replaced two arbitrary-angle segments with horizontal/45° entries to U1 and U2. |
| Segment cleanup | Merged 21 collinear track junctions. Final board has 492 routed segments and 52 through vias. |
| Mechanical | Restored the moved top-right mounting hole to the documented 80 × 80 mm square. Four 3.20 mm NPTH holes are at 5/85 mm in both axes. |
| Legend | Restored the complete 3U / 10 Hz telemetry caption. |

The switching-device, bootstrap, input bypass and inductor placements were reviewed with their local power loops. Component locations, electrical net assignments and the two 0.5 A output ratings are unchanged. The routing inspection plot shows outer copper viewed from the top; internal ground fills and L3 routes are not displayed there. [Outer-layer routing plot](routing-review.png)

## Checks and limits

All 183 numbered physical pins match the compiled Altium schematic nets and the design's pin assignment table, including intentional unused pins. The final native tracks and vias match the independently checked routing coordinates and widths. Clearance, hole and unconnected-item checks report **zero geometry violations and zero unconnected items**. The complete report retains 56 library-lookup warnings because imported Altium footprints are not registered KiCad library entries. [Pin audit](pin-net-audit.csv) · [Complete DRC report](CAM-DRC.json)

Gerbers, drills and IPC-D-356 were regenerated from the final Altium-saved copper. The PDF schematic, assembly locations and dimensioned mounting drawing remain applicable. Firmware source, HEX and its existing build/protocol results are unchanged.

These checks establish CAD connectivity and geometry, not measured regulation or flight qualification. The ±2% requirement, ripple, converter stability, thermal behavior and 10 Hz hardware timing remain subject to the [bench acceptance procedure](../docs/bring-up.md).
