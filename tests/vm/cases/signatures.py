# Positional-only parameters, the order of co_varnames, the annotations functools.wraps copies, and StopIteration.value.
import functools, inspect, json
def t(f, *a, **k):
    try: return f(*a, **k)
    except TypeError as e: return str(e)
def f(a, /): return a
def g(a, b=2, /, c=3, *r, d, e=5, **k): return a, b, c, r, d, e, k
def h(a, b, /, c): return a, b, c
def m(self, /, **k): return self, k
print(f(1), t(f, a=1), t(h, 1, b=2, c=3), t(h, a=1, b=2, c=3), t(h, 1, 2, 3), t(h, 1, c=3), t(h, 1, 2, x=3))
print(g(1, d=4), g(1, d=4, a=7, b=8), g(1, 2, 3, 4, 5, d=6, z=7), m(1, self=2, k=3), t(g, 1, 2, c=3, d=1), t(g, 1, 2, 3, c=3, d=1))
print((lambda x, /, y: (x, y))(1, y=2), t(lambda x, /: x, x=1))
class C:
    def n(self, x, /, *, y=1): return x, y
print(C().n(1, y=2), t(C().n, x=1), t(C().n, 1, z=1))
def v(a, b=2, *c, d, **e): pass
def w(a, *, d, e): pass
def x(*c, d, e=1): pass
for q in (f, g, h, v, w, x, C.n):
    c = q.__code__
    print(c.co_posonlyargcount, c.co_argcount, c.co_kwonlyargcount, c.co_varnames[:7], inspect.signature(q))
print([(p.name, p.kind.name) for p in inspect.signature(g).parameters.values()])
print(inspect.signature(v).bind(1, d=3).arguments, t(inspect.signature(v).bind, 1), t(inspect.signature(f).bind, a=1))
def deco(fn):
    @functools.wraps(fn)
    def inner(*a, **k): return fn(*a, **k)
    return inner
@deco
def note(a: int, b: "str" = "x") -> bool:
    "What note does."
print(note.__name__, note.__doc__, note.__annotations__, inspect.signature(note), note.__wrapped__.__annotations__)
def z(a: int): pass
z.__annotate__ = None
print(z.__annotations__, z.__annotate__)
for bad in ("[1,", "x", "", "{\"a\" 1}", "[1,]"):
    try: json.loads(bad)
    except ValueError as e: print(type(e).__name__, e)
print(StopIteration().value, StopIteration(3).value, StopIteration(3, 4).value)
class S(StopIteration): pass
try: raise S(9)
except StopIteration as e: print(e.value, e.args)
try: raise StopIteration
except StopIteration as e: print(e.value, e.args)
def gen(): yield 1; return 5
i = gen(); next(i)
try: next(i)
except StopIteration as e: print(e.value, e.args)
