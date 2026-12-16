#!/usr/bin/env python3
"""
BareSkies USB bridge: exposes the Pico's server as a normal Minecraft server on TCP.

  pip install pyserial
  python tools/bridge.py [--port COMx] [--listen 25565]

Then connect Minecraft 1.21.8 to localhost (or use --lan to accept LAN clients).
Device log lines are printed here.
"""
import argparse, queue, socket, struct, sys, threading, time

TRACE = None   # file object when --trace is given


class Tracer:
    """Splits a byte stream into length-prefixed packets and logs each one (debugging aid)."""
    def __init__(self, tag):
        self.tag, self.buf = tag, bytearray()

    def feed(self, data):
        if not TRACE:
            return
        self.buf += data
        while True:
            n, shift, i = 0, 0, 0
            while i < len(self.buf) and i < 5:
                b = self.buf[i]; n |= (b & 0x7F) << shift; shift += 7; i += 1
                if not b & 0x80:
                    break
            else:
                return
            if i == 0 or len(self.buf) < i + n:
                return
            body = bytes(self.buf[i:i + n]); del self.buf[:i + n]
            TRACE.write(f"{time.time():.3f} {self.tag} len={n} {body[:48].hex()}\n"); TRACE.flush()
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


def clean_log(payload):
    return "".join(ch for ch in payload.decode("utf-8", "replace") if ch.isprintable())


class Client:
    def __init__(self, sock):
        self.sock = sock
        self.out = queue.Queue(maxsize=256)  # <= 256 KiB per client
        self.trace_c2s, self.trace_s2c = Tracer("C>S"), Tracer("S>C")


class Bridge:
    def __init__(self, port):
        self.ser = serial.Serial(port, 115200, timeout=0.05, write_timeout=1)
        self.ready = True
        self.wlock = threading.Lock()
        self.clients = [None] * MAX_CONNS
        self.slock = threading.RLock()
        self.stats = {"rx": 0, "tx": 0}

    def frame(self, t, c, data=b""):
        with self.wlock:
            for i in range(0, max(len(data), 1), MAX_FRAME):
                part = data[i:i + MAX_FRAME]
                self.ser.write(struct.pack("<BBBH", MAGIC, t, c, len(part)) + part)

    def reconnect(self):
        with self.slock:
            self.ready = False
            self.close_all()
        while True:
            try:
                self.ser.close()
                self.ser.open()
                self.frame(F_HELLO, 0)
                self.ready = True
                return
            except OSError:
                time.sleep(0.5)

    def serial_loop(self):
        buf = bytearray()
        while True:
            try:
                if not self.ready:
                    self.reconnect()
                    buf.clear()
                d = self.ser.read(65536)
            except OSError as e:
                print("[bridge] serial lost:", e)
                buf.clear()
                self.reconnect()
                continue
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
                if n > MAX_FRAME:
                    del buf[0]
                    continue
                if len(buf) < 5 + n:
                    break
                payload = bytes(buf[5:5 + n]); del buf[:5 + n]
                try:
                    self.receive(t, c, payload)
                except OSError:
                    buf.clear()
                    self.reconnect()
                    break

    def receive(self, t, c, payload):
        if t == F_LOG:
            print("[pico]", clean_log(payload), flush=True)
        elif t == F_HELLO:
            with self.slock:
                self.close_all()
                self.frame(F_HELLO, 0)
        elif c < MAX_CONNS and t in (F_DATA, F_CLOSE):
            client = self.clients[c]
            if client:
                self.stats["rx"] += len(payload)
                try:
                    # Queue EOF behind any pending final response (e.g. pong).
                    if t == F_DATA:
                        client.trace_s2c.feed(payload)
                    client.out.put_nowait(payload if t == F_DATA else None)
                except queue.Full:
                    self.drop(c, client, notify=True)

    def drop(self, c, client, notify):
        with self.slock:
            if self.clients[c] is not client:
                return  # old worker, slot already reused
            self.clients[c] = None
            try:
                client.sock.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            client.sock.close()
            try:
                client.out.put_nowait(None)
            except queue.Full:
                pass
            if notify and self.ready:
                try:
                    self.frame(F_CLOSE, c)
                except OSError:
                    self.ready = False

    def close_all(self):
        for c, client in enumerate(self.clients):
            if client:
                self.drop(c, client, notify=False)

    def writer_loop(self, c, client):
        try:
            while self.clients[c] is client:
                data = client.out.get()
                if data is None:
                    self.drop(c, client, notify=False)
                    break
                client.sock.sendall(data)
        except OSError:
            self.drop(c, client, notify=True)

    def client_loop(self, c, client):
        try:
            while True:
                d = client.sock.recv(4096)
                if not d:
                    break
                with self.slock:
                    if self.clients[c] is not client:
                        return
                    self.stats["tx"] += len(d)
                    client.trace_c2s.feed(d)
                    try:
                        self.frame(F_DATA, c, d)
                    except OSError:
                        self.ready = False
                        break
        except OSError:
            pass
        self.drop(c, client, notify=True)

    def serve(self, listen, lan=False):
        self.frame(F_HELLO, 0)
        threading.Thread(target=self.serial_loop, daemon=True).start()
        srv = socket.socket(); srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind(("0.0.0.0" if lan else "127.0.0.1", listen)); srv.listen(8)
        print(f"[bridge] {self.ser.port} <-> tcp :{listen}  (connect Minecraft 1.21.8 to localhost)")
        while True:
            s, addr = srv.accept()
            s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            with self.slock:
                free = [i for i in range(MAX_CONNS) if self.clients[i] is None]
                if not free or not self.ready:
                    s.close()
                    continue
                c = free[0]
                client = self.clients[c] = Client(s)
                try:
                    self.frame(F_OPEN, c)
                except OSError:
                    self.ready = False
                    self.drop(c, client, notify=False)
                    continue
            for worker in (self.writer_loop, self.client_loop):
                threading.Thread(target=worker, args=(c, client), daemon=True).start()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port")
    ap.add_argument("--listen", type=int, default=25565)
    ap.add_argument("--lan", action="store_true", help="listen on all interfaces")
    ap.add_argument("--trace", help="log every packet (both directions, first 48 bytes) to this file")
    a = ap.parse_args()
    global TRACE
    if a.trace:
        TRACE = open(a.trace, "w")
    port = a.port
    t0 = time.time()
    while not port and time.time() - t0 < 15:
        port = find_port() or time.sleep(0.5)
    if not port:
        sys.exit("BareSkies Pico not found on USB")
    Bridge(port).serve(a.listen, a.lan)


if __name__ == "__main__":
    main()
