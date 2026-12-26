# sys.stdout as the programs use it: its buffer, writelines, reconfigure; and re on bytearray and memoryview.
import contextlib, io, re, sys
sys.stdout.buffer.write(b"bytes \xc3\xa9\n"); sys.stdout.buffer.write(memoryview(b"view\n")); sys.stdout.buffer.flush()
sys.stdout.writelines(["a", "b\n"]); sys.stdout.reconfigure(encoding="utf-8", errors="replace"); print(sys.stdout.seekable() in (True, False), sys.stdout.buffer.fileno(), sys.stdout.buffer.writable(), sys.stdout.newlines)
print(hasattr(sys.stdout, "nothing"), hasattr(sys.stderr, "buffer"), sys.stdout.buffer is sys.stdout.buffer)
try: sys.stdout.nothing
except AttributeError as e: print(e)
with contextlib.redirect_stdout(io.TextIOWrapper(io.BytesIO())) as f: print("in"); sys.stdout.flush()
print(f.buffer.getvalue())
for s in (b"ab-cd", bytearray(b"ab-cd"), memoryview(b"ab-cd"), "ab-cd"):
    m = re.fullmatch(b"(?P<x>\\w+)-(\\w+)" if not isinstance(s, str) else "(?P<x>\\w+)-(\\w+)", s)
    d = b"-" if not isinstance(s, str) else "-"
    print(type(s).__name__, m.group(), m[1], m.groups(), m.groupdict(), type(m.string).__name__, m.expand(b"\\1" if d == b"-" else "\\1"))
    print(re.split(d, s), re.findall(d, s), re.sub(d, d * 2, s), re.subn(d, d, s), [x.group() for x in re.finditer(d, s)], re.sub(d, lambda m: m[0] * 3, s), re.sub(b"zz" if d == b"-" else "zz", d, s))
