# Methods: MethodType, equality, __call__ and __get__; slots as member descriptors; static lookup.
import types, inspect, functools
def t(n, f):
    try: print(n, f())
    except Exception as e: print(n, type(e).__name__, e)
def f(self, x=1): return (self, x)
t("mt", lambda: (types.MethodType(f, 5)(2), types.MethodType(f, 5).__self__, types.MethodType(f, 5) == types.MethodType(f, 5)))
t("mt2", lambda: types.MethodType(5, 5))
class A:
    def m(self): return 1
    @classmethod
    def c(cls): return cls.__name__
    @staticmethod
    def s(): return 2
a = A(); a.z = 3
t("static", lambda: (inspect.getattr_static(a, "m") is A.__dict__["m"], type(inspect.getattr_static(a, "c")), type(inspect.getattr_static(a, "s")), inspect.getattr_static(a, "z"), inspect.getattr_static(A, "m") is A.m))
t("mget", lambda: (A.__dict__["c"].__get__(A, A)(), A.__dict__["c"].__get__(a)(), A.__dict__["m"].__get__(a)(), A.__dict__["m"].__get__(a, A)()))
class S: __slots__ = ("q",)
t("slot", lambda: (type(S.q), isinstance(S.q, types.MemberDescriptorType)))
s = S(); s.q = 4; t("slot2", lambda: (S.q.__get__(s, S), S.q.__name__)); 
class C:
    def __init__(self, v): self.v = v
    def __eq__(self, o): return self.v == getattr(o, "v", o)
class W(C):
    def __getattr__(self, n): return getattr(self.v, n)
import sys
t("in", lambda: (W(sys.stdout) in (sys.stderr, sys.stdout), W(3) == 3))
class OW:
    def __getattr__(self, name): return getattr(self._w, name)
    def __setattr__(self, name, value): return setattr(self._w, name, value)
    def ga(self, name): return object.__getattribute__(self, name)
    def __init__(self, w): object.__setattr__(self, "_w", w)
o = OW(C(1)); o.k = 5; t("ow", lambda: (o._w.k, o.k, o.v))
t("kinds", lambda: (isinstance(len, types.BuiltinFunctionType), isinstance([].append, types.BuiltinMethodType), callable(f), type(f) is types.FunctionType))
class B:
    def m(self): pass
b = B(); print(b.m == b.m, hash(b.m) == hash(b.m), b.m == B().m, {b.m: 1}.get(b.m), [].append == [].append)
