# A property has a deleter, a doc and a name, and a class made from property keeps its own ways.
def show(f):
    try: print(f())
    except Exception as e: print(type(e).__name__, e)
class C:
    def g(self): "getter doc"; return self.v
    def s(self, v): self.v = v
    def d(self): self.v = "deleted"
    x = property(g, s, d, "own doc"); y = property(g); z = property(fdel=d, doc="zd")
    @property
    def w(self): "w doc"; return 1
    @w.deleter
    def w(self): self.v = "w gone"
c = C(); c.x = 1; print(c.x, C.x.__doc__, C.y.__doc__, C.z.__doc__, C.w.__doc__); del c.x; print(c.v); del c.w; print(c.v)
show(lambda: delattr(c, "y")); show(lambda: setattr(c, "y", 1)); show(lambda: c.z); print(C.x.fdel is C.d, C.y.fdel, C.x.fget is C.g, C.w.fset)
class lazy(property):
    def __init__(self, fget, name="n"): super().__init__(fget); self.name = name; self.__doc__ = "lazy doc"
    def __get__(self, o, t=None):
        if o is None: return self
        return (self.name, super().__get__(o, t))
class plainsub(property): extra = 4
class D:
    v = 7
    a = lazy(C.g); b = plainsub(C.g, C.s)
    @plainsub
    def e(self): return "e"
    @e.setter
    def e(self, v): self.v = v
d = D(); print(d.a, D.a.name, D.a.__doc__, d.b, isinstance(D.b, property), type(D.b).__name__, D.b.extra, d.e, type(D.e).__name__); d.b = 9; print(d.v); d.e = 10; print(d.v)
class classprop(property):
    def __get__(self, o, t): return self.fget(t)
class F:
    @classprop
    def nm(cls): return cls.__name__
print(F.nm, F().nm)
import abc, functools, enum, types
class G(abc.ABC):
    @property
    @abc.abstractmethod
    def q(self): ...
show(lambda: G()); print(G.q.__isabstractmethod__)
class H(enum.Enum):
    A = 1
    @enum.property
    def twice(self): return self.value * 2
    @types.DynamicClassAttribute
    def th(self): return 3
print(H.A.twice, H.A.th); print(type(C.x), callable(C.x), C.x.__name__, C.w.__name__)
class PC:
    def f(self): return 5
    x = property(f)
c = PC(); p = PC.x
print(c.x)
def t(n, f):
    try: print(n, f())
    except Exception as e: print(n, e)
t("cx", lambda: c.x)
h = p.fget
t("h", lambda: h(c))
t("cf", lambda: PC.f(c))
t("fget", lambda: p.fget(c))
t("get", lambda: p.__get__(c))
g = p.__get__
t("g", lambda: g(c))
