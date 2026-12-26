# super(C, D) with a class D binds as an attribute read from D does.
class M(type):
    def who(cls): return "M.who " + cls.__name__
    @property
    def tag(cls): return "tag of " + cls.__name__
class M2(M):
    def who(cls): return "M2 " + super().who()
    @property
    def tag(cls): return "M2 " + super().tag
class A(metaclass=M2):
    @property
    def x(self): return self._x
    @x.setter
    def x(self, v): self._x = v
    @x.deleter
    def x(self): del self._x
    def plain(self, *a): return ("plain", type(self).__name__, a)
    @classmethod
    def make(cls): return "A.make " + cls.__name__
    @staticmethod
    def st(*a): return ("st", a)
    k = 5
class B(A):
    @property
    def x(self): return super().x + 1
    @x.setter
    def x(self, v): super(B, B).x.__set__(self, v)
    @x.deleter
    def x(self): super(B, B).x.__delete__(self)
    @classmethod
    def make(cls): return "B " + super().make() + str(super().k) + repr(super().st(1))
    @classmethod
    def raw(cls, o): return super().plain(o, 2)
    @classmethod
    def raw2(cls, o): f = super().plain; return f(o, 3)
class C(B): pass
print(super(B, B).x is A.__dict__["x"], super(B, C).x is A.__dict__["x"], super(B, C).plain is A.plain, type(super(B, B).x).__name__)
c = C(); c.x = 3; print(c.x, C.make(), C.raw(c), C.raw2(c), C.who(), C.tag)
del c.x
try: c.x
except AttributeError as e: print("gone", e)
p = A.__dict__["x"]; print(p.__get__(None, A) is p, hasattr(p, "__set__"), hasattr(p, "__delete__"), callable(p.__get__))
c.x = 8; print(p.__get__(c), p.__get__(c, C), p.fget(c), property.__get__(p, c), property.__set__(p, c, 9), c._x)
r = property(lambda s: 1)
for f in (lambda: r.__set__(c, 1), lambda: r.__delete__(c), lambda: property().__get__(c), lambda: C.raw(1) and super(B, B).plain()):
    try: print(f())
    except Exception as e: print(type(e).__name__, e)
class D(dict):
    @classmethod
    def fromkeys(cls, ks, v=None): return super().fromkeys(ks, v)
    def __init_subclass__(cls, **k): super().__init_subclass__(**k); cls.seen = True
class E(D): pass
print(E.fromkeys("ab", 1), type(E.fromkeys("a")).__name__, E.seen)
class I(int):
    @classmethod
    def from_bytes(cls, b): return super().from_bytes(b, "big")
    def __new__(cls, v): return super().__new__(cls, v + 1)
print(I.from_bytes(b"\x01\x02"), type(I.from_bytes(b"\x01")).__name__, I(4))
