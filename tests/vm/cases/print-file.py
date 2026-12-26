# print writes to the file it is given, or to what sys.stdout is at that time.
import contextlib, io, sys
class W:
    def __init__(self): self.t = []; self.n = 0
    def write(self, s): self.t.append(s)
    def flush(self): self.n += 1
w = W(); print("a", file=w); print("b", 2, sep="-", end="!", file=w, flush=True); print(file=w); print("a", None, sep=None, end=None, file=w, flush=0); print(w.t, w.n)
def inner(): print("inner", 1)
s = io.StringIO()
with contextlib.redirect_stdout(s): inner(); sys.stdout.write("written\n"); print("x", end="")
print(repr(s.getvalue()))
e = io.StringIO()
with contextlib.redirect_stderr(e): print("to stderr", file=sys.stderr); inner()
print(repr(e.getvalue()))
with contextlib.redirect_stdout(None): print("nowhere")
print("shown", file=None); print("too", file=sys.stdout)
for bad in (1, object()):
    try: print("x", file=bad)
    except AttributeError as err: print(err)
class Fails:
    def write(self, s): raise OSError("full")
try: print("x", file=Fails())
except OSError as err: print("OSError", err)
class V:
    def __str__(self): return "v" * 3
w = W(); print(V(), V(), file=w); print("".join(w.t), end="")
keep = sys.stdout.write
got = []; sys.stdout.write = got.append; print("patched"); sys.stdout.write = keep; print(got)
for i in range(3000): print(i, file=w)
print(len(w.t))
