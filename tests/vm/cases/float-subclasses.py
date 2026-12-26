# Subclasses of float: identity, arithmetic, comparisons, hashing, formatting, conversions, super(), pickle, Enum and JSON.
import copy, enum, json, math, pickle

class F(float):
    pass

a = F(1.5)
b = F(2.0)
z = F(0.0)
n = F(float("nan"))
a.tag = "ok"

print(type(a).__name__, isinstance(a, F), isinstance(a, float), a.tag)
print(repr(a), str(a), f"{a:.2f}", format(a, "+.1f"))
print(a + b, a - b, a * b, a / b, b // a, b % a, b ** 3, 1 + a, a + 1)
print(-a, +a, abs(F(-2.5)), int(a), float(a), round(a), round(F(1.25), 1))
print(bool(z), bool(a), bool(n), hash(b) == hash(2.0), hash(b) == hash(2))
print(a == 1.5, a != 1.5, a < b, a <= 1.5, b > a, b >= 2.0, n == n, n != n)
print(a.__eq__(1.5), a.__lt__(2.0), float.__eq__(a, 1.5), float.__lt__(a, 2.0), n.__eq__(n))
print(F(10.0) == 10**20, F(1e20) > 10**19, F(1e20) < 10**21)
print(b.is_integer(), a.is_integer(), a.hex(), a.as_integer_ratio(), a.real, a.imag)
print(math.floor(a), math.ceil(a), math.isnan(n), math.isfinite(a))
print(json.dumps([a, b]), json.dumps({a: 1}))

dc = copy.deepcopy(a)
pk = pickle.loads(pickle.dumps(a))
print("copy:", type(dc).__name__, dc, dc == a, type(pk).__name__, pk, pk == a)

class Custom(float):
    def __add__(self, other): return f"add:{float(self)}+{other}"
    def __radd__(self, other): return f"radd:{other}+{float(self)}"
    def __repr__(self): return f"Custom({float(self)})"
    def __bool__(self): return False

c = Custom(3.5)
print(c + 1, 1 + c, repr(c), str(c), f"{c}", format(c, ""), format(c, ".2f"), bool(c))

class SuperFloat(float):
    def __add__(self, other): return super().__add__(other) + 10.0
    def __eq__(self, other): return super().__eq__(other)
    def __lt__(self, other): return super().__lt__(other)

sf = SuperFloat(1.5)
print("super:", sf + 2.0, sf == 1.5, sf < 2.0)

class FloatEnum(float, enum.Enum):
    HALF = 0.5
print("enum:", FloatEnum.HALF == 0.5, hash(FloatEnum.HALF) == hash(0.5))

class BadFloat:
    def __float__(self): return 123
try:
    F(BadFloat())
except TypeError as e:
    print("bad-float:", type(e).__name__)

class BadFloatSub(float):
    def __float__(self): return "nope"
print("bad-float-floor:", math.floor(BadFloatSub(1.5)))
try:
    float(BadFloatSub(1.5))
except TypeError as e:
    print("bad-float-sub:", type(e).__name__)

class Slotted(float):
    __slots__ = ("unit",)
    def __new__(cls, val, unit):
        obj = super().__new__(cls, val)
        obj.unit = unit
        return obj

s = Slotted(4.5, "s")
print(s, s.unit, s + 0.5)
