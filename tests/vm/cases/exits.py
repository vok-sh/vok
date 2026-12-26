# Every way out of a with statement, a try and a loop runs its exit once; and the exception handled before is back.
import sys
def f():
    try: raise ValueError(1)
    except ValueError: return 1
f(); print(sys.exception())
def g():
    for i in range(1):
        try: raise ValueError(1)
        except ValueError: break
    print(sys.exception())
    for i in range(1):
        try: raise ValueError(1)
        except ValueError as e: continue
    print(sys.exception())
g()
n = 0
def h():
    global n
    try: return 1
    finally:
        n += 1; raise KeyError(2)
try: h()
except KeyError as e: print(e, n)
class M:
    def __enter__(self): return self
    def __exit__(self, t, v, tb):
        global n
        n += 1; print("exit", t and t.__name__)
        raise KeyError(3)
def k():
    with M(): return 1
n = 0
try: k()
except KeyError as e: print(e, n)
class Sup:
    def __enter__(self): return self
    def __exit__(self, t, v, tb): print("sup", t and t.__name__); return True
def s():
    with Sup(): return "r"
    return "after"
print(s())
def s2():
    with Sup(), M(): return "r"
    return "after"
print(s2())
def s3():
    with Sup():
        for i in range(3):
            with Sup():
                if i == 1: break
    with Sup(): raise ValueError
    return "end"
print(s3())
class L:
    n = 0
    def __enter__(self): self.n += 1; return self
    def __exit__(self, *a): self.n -= 1
m = L()
def a():
    with m: return 1
def b():
    with m as x: return 1
def c():
    with m:
        for i in range(3):
            return i
def d():
    for i in range(2):
        with m: continue
def e():
    for i in range(2):
        with m: break
def f():
    with m:
        try: return 1
        finally: pass
def g():
    try:
        with m: return 1
    finally: pass
def h():
    with m:
        if 1: return 5
        return 6
def k():
    with m, m: return 1
def y():
    with m: yield 1; return
for fn in (a, b, c, d, e, f, g, h, k, lambda: list(y())): m.n = 0; r = fn(); print(getattr(fn, "__name__", ""), r, m.n)
class T:
    def __init__(self, n): self.n = n
    def __enter__(self): print("in", self.n); return (self.n, 0)
    def __exit__(self, t, v, tb): print("out", self.n, t and t.__name__)
def gen():
    with T("g") as (a, b):
        yield a
        yield b
g = gen(); print(next(g)); g.close()
g = gen(); print(next(g))
try: g.throw(ValueError("x"))
except ValueError as e: print("thrown", e)
print(list(gen()))
def nested(way):
    for i in range(2):
        with T("a"):
            try:
                with T("b"):
                    if way == 0: return "ret"
                    if way == 1: break
                    if way == 2: continue
                    raise OSError
            except OSError: print("caught"); return "exc"
            finally: print("fin", i)
    return "end"
for w in range(4): print(nested(w))
def bad():
    with T("u") as (a, b, c): pass
try: bad()
except ValueError as e: print("unpack")
def over():
    try: return 1
    finally: return 2
def over2():
    while True:
        try: return 1
        finally: break
    return 3
print(over(), over2())
def inner():
    try:
        try: raise ValueError(1)
        except ValueError:
            with T("e"): return 7
    finally: print("last")
print(inner())
