# Compressed files: written, read, in text; and what a buffered file gives a raw stream of the program.
import gzip, io, os
d = os.path.join(os.environ.get("TMPDIR", "/tmp"), f"vok-gzip-{os.getpid()}")
os.mkdir(d)
p = os.path.join(d, "f")
try:
    for m in (gzip,):
        with m.open(p, "wb") as f: print(m.__name__, f.write(b"line one\n" * 3000), f.write(memoryview(b"abc")))
        with m.open(p) as f: print(len(f.read()))
        with m.open(p, "wt") as f: f.write("text é")
        with m.open(p) as f: print(f.read())
finally:
    if os.path.exists(p): os.unlink(p)
    os.rmdir(d)
class Raw(io.RawIOBase):
    def writable(self): return True
    def write(self, b): v = memoryview(b); print(type(b).__name__, b.readonly, b.tobytes(), bytes(v[1:3]), len(b), v.nbytes, flush=True); return len(b)
with io.BufferedWriter(Raw()) as f: f.write(b"a stream")
