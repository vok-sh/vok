# Attributes made on lookup, repetition from the left, partialmethod, an object's __dict__ given anew, and range's fields.
def t(n, f):
    try: print(n, f())
    except Exception as e: print(n, type(e).__name__, e)
class TT(tuple):
    parent = None
    def __getattr__(self, v):
        if not v or not v[0].isupper(): return tuple.__getattribute__(self, v)
        new = TT(self + (v,)); setattr(self, v, new); new.parent = self; return new
T = TT(); t("tok", lambda: (T.Text, T.Text.White, T.Text is T.Text, T.Text.parent is T))
r = range(1, 9, 2); t("range", lambda: (r.start, r.stop, r.step, r.index(3), r.count(3), hash(r) == hash(range(1, 9, 2)), r == range(1, 8, 2), r[1:], r[::-1]))
t("mul", lambda: (2 * [1], [0] * 2, 2 * (1,), 2 * "a", 2 * b"a", True * [1])); n = 3
t("mul2", lambda: n * [None] + [1]); t("mulf", lambda: 1.0 * [1])
import functools
class C:
    def f(self, a, b=1): return (a, b)
    g = functools.partialmethod(f, 5); h = functools.partialmethod(f, b=7)
t("pm", lambda: (C().g(), C().h(2)))
import dataclasses
@dataclasses.dataclass
class D:
    a: int
    b: int = 2
    def copy(self): x = D.__new__(D); x.__dict__ = self.__dict__.copy(); return x
d = D(1); c = d.copy(); c.a = 9; t("dict=", lambda: (d, c, c.__dict__)); c.b = 5; t("dict2", lambda: (c.b, c.__dict__, vars(c)))
class E: pass
