# ctypes: C's own metaclasses, structures, arrays, callbacks and foreign calls.
import ctypes
print(ctypes.sizeof(ctypes.c_int), ctypes.c_int(5).value, type(ctypes.c_int))
class P(ctypes.Structure): _fields_ = [("x", ctypes.c_int), ("y", ctypes.c_double)]
p = P(1, 2.5); p.x = 7; print(p.x, p.y, ctypes.sizeof(P), P.x.offset, P.y.offset)
libc = ctypes.CDLL(None); print(libc.abs(-4), libc.strlen(b"hello"))
A = ctypes.c_int * 3; a = A(1, 2, 3); a[1] = 9; print(list(a), len(a))
b = ctypes.create_string_buffer(b"abc", 8); print(b.value, len(b), b.raw)
q = ctypes.pointer(p); q.contents.x = 3; print(p.x)
f = libc.strtol; f.argtypes = [ctypes.c_char_p, ctypes.c_void_p, ctypes.c_int]; f.restype = ctypes.c_long; print(f(b"42", None, 10))
C = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_int); print(C(lambda x: x * 2)(21))
class U(ctypes.Union):
    _fields_ = [("i", ctypes.c_uint32), ("b", ctypes.c_uint8 * 4)]
    def low(self): return self.b[0]
u = U(i=258); print(list(u.b), u.low())
print(ctypes.string_at(ctypes.addressof(b)), ctypes.byref(p) is not None)
