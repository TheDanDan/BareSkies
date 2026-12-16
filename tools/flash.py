#!/usr/bin/env python3
"""Flash a UF2 to the Pico without pressing BOOTSEL (1200-baud touch), Windows/Linux/macOS.
   python tools/flash.py [build_pico/bareskies.uf2]"""
import argparse, os, shutil, string, sys, time
import serial, serial.tools.list_ports

def find_drive():
    cands = [f"{d}:\\" for d in string.ascii_uppercase] if os.name == "nt" else \
        [os.path.join(b, n) for b in ("/media/" + os.environ.get("USER", ""), "/run/media/" + os.environ.get("USER", ""), "/Volumes") if os.path.isdir(b) for n in os.listdir(b)]
    for d in cands:
        if os.path.exists(os.path.join(d, "INFO_UF2.TXT")):
            return d
    return None


def touch_ports(any_pico=False):
    for p in serial.tools.list_ports.comports():
        if p.vid != 0x2E8A or (not any_pico and p.pid != 0x000A):
            continue
        print("rebooting", p.device, "into bootloader")
        try:
            with serial.Serial(p.device, 1200):
                time.sleep(0.1)
        except OSError as exc:
            print(exc, file=sys.stderr)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("uf2", nargs="?", default=os.path.join(os.path.dirname(__file__), "..", "build_pico", "bareskies.uf2"))
    parser.add_argument("--any", action="store_true", help="touch any Raspberry Pi USB serial PID")
    args = parser.parse_args()
    drive = find_drive()
    if not drive:
        touch_ports(args.any)
        t0 = time.time()
        while not drive and time.time() - t0 < 15:
            time.sleep(0.3); drive = find_drive()
    if not drive:
        sys.exit("No RPI-RP2 drive: hold BOOTSEL while plugging in the Pico")
    print("copying", args.uf2, "->", drive)
    shutil.copy(args.uf2, drive)
    t0 = time.time()
    while time.time() - t0 < 15:
        if any(p.vid == 0x2E8A and p.pid == 0x000A for p in serial.tools.list_ports.comports()):
            print("BareSkies is up"); break
        time.sleep(0.3)


if __name__ == "__main__":
    main()
