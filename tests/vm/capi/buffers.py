# Buffers that C fills for Python, and Python for C: sockets, files, and a raw stream's readinto.
import io, os, socket, struct, functools
a, b = socket.socketpair()
a.sendall(b"hello world")
k = bytearray(20); print(b.recv_into(k, 5), k)
m = memoryview(k); print(b.recv_into(m, 3), k); print(b.recv_into(k), k)
print(b.recvfrom_into(bytearray(1)) if False else "", a.close(), b.close())
d = os.path.join(os.environ.get("TMPDIR", "/tmp"), f"vok-buffers-{os.getpid()}")
os.mkdir(d)
p = os.path.join(d, "f")
try:
    with open(p, "wb") as f: f.write(b"0123456789")
    for buffering in (0, -1):
        with open(p, "rb", buffering=buffering) as f:
            k = bytearray(4); print(f.readinto(k), k, f.readinto(memoryview(k)), k, f.readinto(k), k)
    fd = os.open(p, os.O_RDONLY); k = [bytearray(3), bytearray(4)]; print(os.readv(fd, k), k); os.close(fd)
finally:
    if os.path.exists(p): os.unlink(p)
    os.rmdir(d)
f = io.BytesIO(b"hello"); k = bytearray(3); print(f.readinto(k), k, f.readinto1(k), k, f.readinto(k), k)
struct.pack_into("<I", k := bytearray(8), 2, 77); print(k, struct.unpack_from("<I", k, 2))
class R(io.RawIOBase):
    n = 0
    def readable(self): return True
    def readinto(self, x):
        self.n += 1
        if self.n > 3 or type(x) is not bytearray: return 0
        x[:2] = b"hi"; return 2
print(R().read(5), R().readall())
k = bytearray(4); print(functools.partial(lambda x: x.extend(b"zz"), k)(), k)
big = bytearray(1 << 20); f = io.BytesIO(bytes(range(256)) * 4096); print(f.readinto(big), big == bytes(range(256)) * 4096)
