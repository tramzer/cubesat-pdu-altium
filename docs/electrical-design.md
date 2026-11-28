# Power and sensing

## Power path and design envelope

J1 supplies F1 (1.5 A fast fuse), D1 (series Schottky), and RS1 (20 mΩ). D2 is a 15 V standoff TVS on the protected side of D1. Both converters connect to VIN after RS1. U1 and U2 each use the FPWM 500 kHz LMR51420XFDDCR. EN is tied to VIN. The 5 V and 3.3 V outputs start independently. The input capacitor group, local ceramic bypasses, ground vias and switching paths are adjacent to their respective devices. The L2 ground plane provides the high-frequency return.

Simultaneous external load is 4.15 W. Allowing 0.10 W for telemetry, 80% minimum design efficiency at the selected operating point and 0.6 V for input protection gives 4.25 / [0.80 × (8 − 0.6)] = 0.72 A at the 8 V corner. The specified 0.80 A source capability includes startup margin to be tested with the actual array I–V curve. A panel falls out of regulation when available power falls below demand. Neither the fuse nor the converter switching-current limit controls the photovoltaic operating point. The fuse protects against sufficiently energetic upstream faults; a current-limited array may never clear it. [TI regulator data sheet, especially sections 7–9](https://www.ti.com/lit/ds/symlink/lmr51420.pdf)

RS2/RS3 sit after the respective inductors and before the regulated capacitors. The positive feedback pickup goes directly to each output connector's pin 1 through R15/R25. It compensates shunt and outgoing trace drop within the control-loop bandwidth. The lower feedback leg returns to board ground. Voltage tolerances apply at the mated board connector solder pins with local return. Harness and connector contact drops at a remote load require a separate allocation.

At 15 V input, 450 kHz minimum switching frequency and −20% inductance, approximate peak-to-peak ripple current is 0.93 A for 5 V and 0.87 A for 3.3 V. Peak current is approximately 0.97 A for a 0.50 A 5 V load and 0.96 A for 0.52 A total on 3.3 V. Selected 10 µH and 8.2 µH XGL5030 inductors exceed these values. The board uses the 1.18 × 4.70 mm land pattern common to these packages. Each output uses two 22 µF / 16 V X7R capacitors. At least 24 µF combined effective capacitance and 2 mΩ or less combined effective ESR are design assumptions for the ripple estimate. Check the installed parts at bias and temperature and verify loop response on the board. [Coilcraft XGL5030 data sheet](https://www.coilcraft.com/getmedia/e64ac115-95f2-45c7-b798-1b3769b91583/xgl5030.pdf) · [TI recommended output filters](https://www.ti.com/lit/ds/symlink/lmr51420.pdf)

## ±2% steady-state connector voltage

The nominal relation is Vout = VFB × (1 + RT/RB). R16/R17 are 22 kΩ / 3 kΩ. R26 is 27 kΩ and R27 + R28 total 6 kΩ. The calculator uses the worst opposite corners of upper and lower resistances. Both resistors in the 3.3 V lower chain can drift in the same direction.

| Budget entry | 5 V | 3.3 V | Basis |
|---|---:|---:|---|
| Reference | 0.591–0.609 V | 0.591–0.609 V | TI minimum/maximum |
| Individual resistor error | ±0.085% | ±0.085% | ±0.05% initial, ±10 ppm/°C, max 35 °C from 25 °C |
| FB leakage allowance | ±1.10 mV | ±1.35 mV | 50 nA × RT. TI specifies the leakage test at VFB = 1.2 V. |
| Component-only corners | 4.91654–5.08370 V | 3.24463–3.35551 V | Multiplicative divider/reference corners plus leakage |
| Additional static line/load error | ±2.50 mV | ±1.65 mV | 0.05% engineering allocation |
| Sense/return difference | ±2.50 mV | ±1.65 mV | 0.05% engineering allocation |
| Ripple, peak from mean | ±9.50 mV | ±6.27 mV | 0.19% engineering allocation, equivalent to 19.00 / 12.54 mV peak-to-peak for symmetric ripple |
| **Total including allocations** | **4.90204–5.09820 V** | **3.23506–3.36508 V** | **−1.959/+1.964%, −1.968/+1.972%** |

Run python3 tools/rail_budget.py from the repository root. The last three entries are verification targets. Ripple from the elementary buck estimate ΔI/[8 f Ceff] + ΔI × ESR is 12.6 mVpp for 5 V and 11.8 mVpp for 3.3 V at the 24 µF, 2 mΩ corner. Switching spikes and component variation make the 3.3 V rail the tighter bench check. Measure positive and negative peak error individually, including at very light load. Startup, load-step excursion, aging and radiation drift require separate measurements. [Susumu RG resistor specifications](https://www.susumu.co.jp/common/pdf/n_catalog_partition01_en.pdf) · [Regulator limits](https://www.ti.com/lit/ds/symlink/lmr51420.pdf)

## Sensors and telemetry

U3 is an INA3221. Channel 1 measures VIN after RS1, channel 2 measures V5 after RS2, and channel 3 measures V33 after RS3. R11/R12, R13/R14 and R23/R24 are dedicated Kelvin links. Positive measured current flows from array to board or converter to load. The 3.3 V measurement includes the telemetry electronics. A 40 µV shunt count corresponds to 2 mA with a 20 mΩ shunt. Bus voltage has 8 mV resolution. Each 100 ms epoch triggers all six conversions as one single-shot group. The firmware checks CVRF before accepting all six registers. The shunts are 1% nominal. For telemetry accuracy, combine shunt tolerance, monitor gain/offset, quantization and any calibration factors. [INA3221 data sheet](https://www.ti.com/lit/ds/symlink/ina3221.pdf)

U4, a TMP75B near the converters, measures local PCB temperature. A one-shot conversion takes up to 35 ms; firmware reads the result after a 40 ms guard interval. The sensor produces signed 12-bit data at 0.0625 °C/count. It measures the temperature of its own location. U5's timer runs from the external 8 MHz oscillator at Y1. A private software I²C bus on PC0/PC1 talks to U3 and U4 while separate hardware peripherals serve the external OBC. [TMP75B data sheet](https://www.ti.com/lit/ds/symlink/tmp75b.pdf) · [ATmega328P data sheet](https://ww1.microchip.com/downloads/en/DeviceDoc/ATmega48A-PA-88A-PA-168A-PA-328-P-DS-DS40002061A.pdf)
