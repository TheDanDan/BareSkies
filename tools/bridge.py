#!/usr/bin/env python3
"""
BareSkies USB bridge: exposes the Pico's server as a normal Minecraft server on TCP.

  pip install pyserial
  python tools/bridge.py [--port COMx] [--listen 25565]

Then connect Minecraft 1.21.8 to localhost (or this PC's LAN IP).
Device log lines are printed here.
"""
import argparse, socket, struct, sys, threading, time
import serial, serial.tools.list_ports

MAGIC = 0xB5
F_OPEN, F_DATA, F_CLOSE, F_BOOTSEL, F_HELLO, F_LOG = 1, 2, 3, 4, 5, 6
MAX_CONNS = 6
MAX_FRAME = 1024


def find_port():
    for p in serial.tools.list_ports.comports():
        if p.vid == 0x2E8A and (p.product or "").startswith("BareSkies") or (p.vid == 0x2E8A and p.pid == 0x000A):
            return p.device
    return None


class Bridge:
    def __init__(self, port):
        self.ser = serial.Serial(port, 115200, timeout=0.05)
        self.wlock = threading.Lock()
        self.socks = [None] * MAX_CONNS
        self.slock = threading.Lock()
        self.stats = {"rx": 0, "tx": 0}

    def frame(self, t, c, data=b""):
        with self.wlock:
            for i in range(0, max(len(data), 1), MAX_FRAME):
                part = data[i:i + MAX_FRAME]
                self.ser.write(struct.pack("<BBBH", MAGIC, t, c, len(part)) + part)

    def serial_loop(self):
        buf = bytearray()
        while True:
            try:
                d = self.ser.read(65536)
            except serial.SerialException as e:
                print("[bridge] serial lost:", e); self.close_all(); sys.exit(1)
            if not d:
                continue
            buf += d
            while True:
                if len(buf) < 5:
                    break
                if buf[0] != MAGIC:
                    i = buf.find(bytes([MAGIC]))
                    del buf[:i if i >= 0 else len(buf)]
                    continue
                t, c, n = buf[1], buf[2], buf[3] | (buf[4] << 8)
                if len(buf) < 5 + n:
                    break
                payload = bytes(buf[5:5 + n]); del buf[:5 + n]
                if t == F_LOG:
                    sys.stdout.write("[pico] " + payload.decode("utf-8", "replace")); sys.stdout.flush()
                elif t == F_DATA and c < MAX_CONNS:
                    s = self.socks[c]
                    self.stats["rx"] += n
                    if s:
                        try: s.sendall(payload)
                        except OSError: self.drop(c, notify=True)
                elif t == F_CLOSE and c < MAX_CONNS:
                    self.drop(c, notify=False)

    def drop(self, c, notify):
        with self.slock:
            s, self.socks[c] = self.socks[c], None
        if s:
            try: s.shutdown(socket.SHUT_RDWR)
            except OSError: pass
            s.close()
            if notify: self.frame(F_CLOSE, c)

    def close_all(self):
        for c in range(MAX_CONNS):
            self.drop(c, notify=False)

    def client_loop(self, c, s):
        try:
            while True:
                d = s.recv(4096)
                if not d: break
                self.stats["tx"] += len(d)
                self.frame(F_DATA, c, d)
        except OSError:
            pass
        if self.socks[c] is s:
            self.drop(c, notify=True)

    def serve(self, listen):
        self.frame(F_HELLO, 0)
        threading.Thread(target=self.serial_loop, daemon=True).start()
        srv = socket.socket(); srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind(("0.0.0.0", listen)); srv.listen(8)
        print(f"[bridge] {self.ser.port} <-> tcp :{listen}  (connect Minecraft 1.21.8 to localhost)")
        while True:
            s, addr = srv.accept()
            s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            with self.slock:
                free = [i for i in range(MAX_CONNS) if self.socks[i] is None]
                if not free:
                    s.close(); continue
                c = free[0]; self.socks[c] = s
            self.frame(F_OPEN, c)
            threading.Thread(target=self.client_loop, args=(c, s), daemon=True).start()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port")
    ap.add_argument("--listen", type=int, default=25565)
    a = ap.parse_args()
    port = a.port
    t0 = time.time()
    while not port and time.time() - t0 < 15:
        port = find_port() or time.sleep(0.5)
    if not port:
        sys.exit("BareSkies Pico not found on USB")
    Bridge(port).serve(a.listen)


if __name__ == "__main__":
    main()
