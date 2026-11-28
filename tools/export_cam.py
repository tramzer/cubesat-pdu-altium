"""Regenerate prototype CAM from an Altium-saved PcbDoc using KiCad 9 Python.

Example on Windows, from the repository root:
  & 'C:/Program Files/KiCad/9.0/bin/python.exe' tools/export_cam.py --out build/cam
Repour and save in Altium before running. The destination must be a new directory.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

import wx
wx.DisableAsserts()
import pcbnew


def run(cli, *args):
    result = subprocess.run([str(cli), *map(str, args)], capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(result.stdout + result.stderr)
    return result.stdout.strip()


def main():
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--board", type=Path, default=root / "hardware/PDU-A.PcbDoc")
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--cli", type=Path)
    args = parser.parse_args()
    cli = args.cli or Path(sys.executable).with_name("kicad-cli.exe")
    if not cli.is_file():
        found = shutil.which("kicad-cli")
        if not found:
            raise RuntimeError("Supply --cli with the KiCad CLI executable")
        cli = Path(found)
    if args.out.exists():
        raise FileExistsError(f"Use a new output directory: {args.out}")

    board = pcbnew.LoadBoard(str(args.board.resolve()), pcbnew.PCB_IO_MGR.ALTIUM_DESIGNER)
    if not board or board.GetCopperLayerCount() != 4:
        raise ValueError("Expected the four-layer PDU-A board")
    zones = list(board.Zones())
    if len(zones) != 2 or any(z.GetNetname() != "GND" or not z.IsFilled() for z in zones):
        raise ValueError("Repour both GND polygons in Altium, save, then retry")

    # The importer assigns its 0.50 mm default to stored filled polygons.
    # Preserve the Altium-filled geometry and use the native board clearance for DRC.
    clearance = board.GetDesignSettings().m_MinClearance
    for zone in zones:
        zone.SetLocalClearance(clearance)

    # Altium can prefix physical mask names with the substack name.
    # Keep release filenames stable without changing mask geometry.
    board.SetLayerName(pcbnew.F_Mask, "Top Solder")
    board.SetLayerName(pcbnew.B_Mask, "Bottom Solder")

    args.out.mkdir(parents=True)
    with tempfile.TemporaryDirectory(prefix="pdu-cam-") as temp:
        source = Path(temp) / "PDU-A.kicad_pcb"
        pcbnew.SaveBoard(str(source), board)
        report = args.out / "CAM-DRC.json"
        run(cli, "pcb", "drc", "--format", "json", "-o", report, source)
        drc = json.loads(report.read_text(encoding="utf-8"))
        blockers = drc["unconnected_items"] + [
            v for v in drc["violations"] if v["type"] != "lib_footprint_issues"
        ]
        if blockers:
            raise RuntimeError(f"Resolve {len(blockers)} geometry/connectivity findings in {report}")
        print("DRC", dict(Counter(v["type"] for v in drc["violations"])),
              "unconnected", len(drc["unconnected_items"]))
        layers = "F.Cu,In1.Cu,In2.Cu,B.Cu,F.Mask,B.Mask,F.Silkscreen,F.Paste,Edge.Cuts"
        run(cli, "pcb", "export", "gerbers", "--layers", layers,
            "--use-drill-file-origin", "--precision", "6", "-o", args.out, source)
        run(cli, "pcb", "export", "drill", "--excellon-units", "mm",
            "--drill-origin", "plot", "--excellon-separate-th", "-o", args.out, source)
        run(cli, "pcb", "export", "ipcd356", "-o", args.out / "PDU-A.d356", source)

    # KiCad's Altium importer uses a generic dielectric buildup in its job file.
    # Apply the released Rev A fabrication specification to the metadata only.
    job_path = args.out / "PDU-A-job.gbrjob"
    job = json.loads(job_path.read_text(encoding="utf-8"))
    job["GeneralSpecs"].update(Size={"X": 90, "Y": 90}, BoardThickness=1.60, Finish="ENIG")
    job["GeneralSpecs"]["ProjectId"].update(Name="PDU-A", Revision="A")
    thickness = iter([0.18, 1.10, 0.18])
    for layer in job["MaterialStackup"]:
        if layer["Type"] == "Dielectric":
            layer["Thickness"] = next(thickness)
    job_path.write_text(json.dumps(job, indent=2) + "\n", encoding="utf-8")
    print(f"Gerbers, drills, electrical test netlist and DRC report written to {args.out}")


if __name__ == "__main__":
    main()
