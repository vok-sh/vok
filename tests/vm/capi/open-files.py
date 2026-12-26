# The end of a program: its atexit functions run, the last one first, and the files it left open are written.
import atexit, io, os, sys
def out(mode="w"): return os.fdopen(os.dup(1), mode)
class Raw(io.RawIOBase):
    def writable(self): return True
    def write(self, b): os.write(1, b"raw " + bytes(b)); return len(b)
def early(*a, **k): os.write(1, f"early {a} {k}\n".encode())
def never(): os.write(1, b"never\n")
def bad(): raise ValueError("written to stderr")
def late(): os.write(1, b"late\n"); text.write("and from atexit\n"); atexit.register(early, "registered late")
text = out(); text.write("text é\n")
full = open("/dev/full", "w"); full.write("no room")
r, w = os.pipe(); os.close(r); pipe = os.fdopen(w, "w"); pipe.write("nobody reads")
atexit.register(early, 1, two=2); atexit.register(never); atexit.register(bad); atexit.register(late); atexit.unregister(never)
if "raw" in sys.argv: raw = io.BufferedWriter(Raw()); raw.write(b"stream\n")
print("main", flush=True)
sys.exit(0)
