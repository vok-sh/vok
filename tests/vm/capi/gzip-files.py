# Compressed files: written, read, in text, in a tar; and what a buffered file gives a raw stream of the program.
import bz2, gzip, io, lzma, os, tarfile, tempfile
with tempfile.TemporaryDirectory() as d:
    p = os.path.join(d, "f")
    for m in (gzip, bz2, lzma):
        with m.open(p, "wb") as f: print(m.__name__, f.write(b"line one\n" * 3000), f.write(memoryview(b"abc")))
        with m.open(p) as f: print(len(f.read()))
        with m.open(p, "wt") as f: f.write("text é")
        with m.open(p) as f: print(f.read())
    with tarfile.open(p, "w:gz") as t: i = tarfile.TarInfo("n"); i.size = 5; t.addfile(i, io.BytesIO(b"abcde"))
    with gzip.open(p) as f: data = f.read()
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:") as t: print(t.getnames(), t.extractfile("n").read())
class Raw(io.RawIOBase):
    def writable(self): return True
    def write(self, b): v = memoryview(b); print(type(b).__name__, b.readonly, b.tobytes(), bytes(v[1:3]), len(b), v.nbytes, flush=True); return len(b)
with io.BufferedWriter(Raw()) as f: f.write(b"a stream")
