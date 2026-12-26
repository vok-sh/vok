# The hash, order and equality of the subclasses of built-in values, with a base that has its own.
import enum
class E(enum.IntEnum): A = 414; B = 2
class S(enum.StrEnum): X = "x"
class F(enum.IntFlag): P = 1; Q = 2
class Mix:
    def __hash__(self): return 7
    def __eq__(self, o): return False
    def __str__(self): return "mix"
    def __len__(self): return 99
    def __bool__(self): return False
    def __lt__(self, o): return "mixlt"
    def __add__(self, o): return "mixadd"
    def __contains__(self, o): return "c"
    def __iter__(self): return iter("mix")
class I(int, Mix): pass
class M(Mix, int): pass
class T(tuple, Mix): pass
class St(str, Mix): pass
class L(list, Mix): pass
class D(dict, Mix): pass
def t(f):
    try: return f()
    except Exception as e: return type(e).__name__
for k in (E.A, F.P, F.P | F.Q): print(hash(k) == hash(int(k)), {k: 1}.get(int(k)), {int(k): 1}.get(k), int(k) in {k}, k in {int(k)})
print({S.X: 1}["x"], {"x": 1}[S.X], hash(S.X) == hash("x"))
for v, p in ((I(3), 3), (M(3), 3), (T((1, 2)), (1, 2)), (St("ab"), "ab")): print(type(v).__name__, hash(v) == hash(p), t(lambda: hash(v) == 7), v == p, p == v, p in {v}, v in {p}, bool(v), str(v), t(lambda: v < v), t(lambda: v + v))
for v in (L([1]), D(a=1)): print(type(v).__name__, t(lambda: hash(v)), len(v), bool(v), list(v), v == [1], str(v), 1 in v)
