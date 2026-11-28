"""Compare a frame from the compiled C encoder with the flight-computer decoder."""
import sys
from read_telemetry import decode, FRAME
frame=bytes.fromhex(sys.argv[1])
result=decode(frame)
assert FRAME.size==30
assert result["sequence"]==42 and result["trigger_ms"]==4200
assert result["input"]=={"mV":12000,"mA":310}
assert result["rail5"]=={"mV":5000,"mA":420}
assert result["rail3v3"]=={"mV":3296,"mA":342}
assert result["board_degC"]==-6.25 and len(result["flags"])==2
for bad in [frame[:-1],bytes([0])+frame[1:],frame[:-1]+bytes([frame[-1]^1])]:
    try: decode(bad)
    except ValueError: continue
    raise AssertionError("bad frame accepted")
print("C/host round trip, signed values, validity flags, length, signature and CRC checks passed")
