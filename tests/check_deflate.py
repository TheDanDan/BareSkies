import struct, subprocess, sys, zlib, os, tempfile
exe = sys.argv[1]
path = os.path.join(tempfile.gettempdir(), "bareskies_deflate_cases.bin")
subprocess.check_call([exe, path])
data = open(path, "rb").read(); i = 0; n = 0; raw_total = comp_total = 0
while i < len(data):
    rl = struct.unpack_from("<i", data, i)[0]; i += 4; raw = data[i:i+rl]; i += rl
    cl = struct.unpack_from("<i", data, i)[0]; i += 4; comp = data[i:i+cl]; i += cl
    out = zlib.decompress(comp)
    assert out == raw, f"case {n}: mismatch ({len(out)} vs {len(raw)})"
    n += 1; raw_total += rl; comp_total += cl
print(f"{n} deflate cases inflate correctly with zlib ({comp_total*100//max(raw_total,1)}% of input)")
