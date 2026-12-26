# memoryview over bytes, bytearray and C buffers; and buffers that C or Python fills for the other.
import array
def t(f):
    try: print(f())
    except Exception as e: print(type(e).__name__, e)
b = bytearray(b"abcdef")
m = memoryview(b); n = memoryview(m); n[0] = 65; t(lambda: (b, bytes(n), n.obj is b, n == m, len(n), n.format, n.readonly))
o = memoryview(m[2:4]); t(lambda: (bytes(o), o.obj is b, o.nbytes)); o[1] = 90; print(b)
with memoryview(b) as v, v.cast("B") as c: t(lambda: (bytes(c), c.nbytes, c.itemsize, c.contiguous, c.shape))
t(lambda: bytes(c))
t(lambda: memoryview(b"xy").readonly); t(lambda: memoryview(array.array("B", [1, 2])).tolist()); t(lambda: memoryview(5))
t(lambda: m.tobytes()); t(lambda: m.hex()); t(lambda: list(m[::2])); t(lambda: b"".join([m, n])); t(lambda: m.toreadonly().readonly)
import io
f = io.BytesIO(b"hello"); k = bytearray(3); print(f.readinto(memoryview(k)), k); print(f.readinto(memoryview(k)[1:]), k)
class R(io.RawIOBase):
    def readable(self): return True
    def readinto(self, x): x[:2] = b"hi"; return 2
r = io.BufferedReader(R()); print(r.read1(2), r.read(3)); print(R().read(5))
import io, functools, struct
class R(io.RawIOBase):
    n = 0
    def readable(self): return True
    def readinto(self, x):
        if R.n > 5: return 0
        k = min(len(x), 3); x[:k] = b"abc"[:k]; R.n += 1; return k
print(R().read(5)); r = io.BufferedReader(R(), 8); print(r.read(4), r.readline()); print(io.BufferedReader(R()).read()); R.n = 0
print(io.TextIOWrapper(io.BufferedReader(R())).read())
b = bytearray(8); struct.pack_into("<I", b, 2, 77); print(b, struct.unpack_from("<I", memoryview(b)[2:]))
b = bytearray(4); print(functools.partial(lambda x: x.extend(b"zz"), b)(), b)
print(io.BytesIO(b).readinto1(memoryview(b)[1:3]), b)
import socket, os, io
a, b = socket.socketpair()
a.sendall(b"hello world")
k = bytearray(20); print(b.recv_into(k, 5), k)
m = memoryview(k); print(b.recv_into(m[5:], 3), k); print(b.recv_into(m[8:]), k)
print(bytes(m[:11]))
