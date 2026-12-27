# Gzipped tar archives written and read through tarfile and gzip.
import gzip, io, os, tarfile
d = os.path.join(os.environ.get("TMPDIR", "/tmp"), f"vok-tar-{os.getpid()}")
os.mkdir(d)
p = os.path.join(d, "f")
try:
    with tarfile.open(p, "w:gz") as t: i = tarfile.TarInfo("n"); i.size = 5; t.addfile(i, io.BytesIO(b"abcde"))
    with gzip.open(p) as f: data = f.read()
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:") as t: print(t.getnames(), t.extractfile("n").read())
finally:
    if os.path.exists(p): os.unlink(p)
    os.rmdir(d)
