"""Read one PDU frame from I2C, SPI or a hex capture. Only live modes need Linux drivers."""
import argparse
import binascii
import json
import struct
import time

FRAME = struct.Struct("<2sBBHIIHhHhHhhH")
FLAGS = {1:"monitor_valid", 2:"temperature_valid", 4:"5V_out_of_range",
         8:"3V3_out_of_range", 16:"missed_sampling_deadline", 32:"boot"}

def decode(frame):
    if len(frame) != FRAME.size:
        raise ValueError(f"expected {FRAME.size} bytes, received {len(frame)}")
    magic, version, size, flags, seq, stamp, v1, i1, v2, i2, v3, i3, temp, crc = FRAME.unpack(frame)
    if (magic,version,size) != (b"PD",1,FRAME.size):
        raise ValueError("unknown frame signature, version or length")
    if binascii.crc_hqx(frame[:-2],0xffff) != crc:
        raise ValueError("CRC-16 mismatch")
    result = {"sequence":seq, "trigger_ms":stamp, "flags":[v for k,v in FLAGS.items() if flags&k]}
    for name,mv,ma in [("input",v1,i1),("rail5",v2,i2),("rail3v3",v3,i3)]:
        result[name] = {"mV":mv,"mA":ma} if flags&1 else None
    result["board_degC"] = temp/100 if flags&2 else None
    return result

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    group=parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--i2c",type=int,metavar="BUS")
    group.add_argument("--spi",metavar="BUS.DEVICE")
    group.add_argument("--hex",metavar="FRAME")
    parser.add_argument("--count",type=int,default=1,help="0 streams until interrupted")
    args=parser.parse_args()
    if args.hex is not None:
        print(json.dumps(decode(bytes.fromhex(args.hex)))); return
    if args.count<0: parser.error("--count must be nonnegative")
    if args.i2c is not None:
        from smbus2 import SMBus,i2c_msg
        dev=SMBus(args.i2c)
        def read():
            msg=i2c_msg.read(0x2a,FRAME.size);dev.i2c_rdwr(msg);return bytes(msg)
    else:
        import spidev
        bus,cs=map(int,args.spi.split("."))
        dev=spidev.SpiDev();dev.open(bus,cs);dev.mode=0;dev.max_speed_hz=4000
        def read():
            return bytes(dev.xfer2([0xa5]+[0]*FRAME.size)[1:])
    prev=None; n=0; deadline=time.monotonic()
    try:
        while not args.count or n<args.count:
            result=decode(read())
            current=result["sequence"]
            if prev is not None: result["sequence_delta_mod32"]=(current-prev)&0xffffffff
            print(json.dumps(result),flush=True)
            prev=current; n+=1
            if args.count and n==args.count: break
            deadline+=0.1
            time.sleep(max(0,deadline-time.monotonic()))
    finally:
        dev.close()
if __name__=="__main__": main()
