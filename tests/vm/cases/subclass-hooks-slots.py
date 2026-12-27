# Value subclass hooks (int/float/bool/str/tuple/complex), unbound built-in __repr__, __slots__/__dict__, ExceptionGroup kwargs.


def t(f):
    try:
        return f()
    except Exception as e:
        return f"{type(e).__name__}: {e}"


# 1. bool and unbound built-in __repr__
def bool_sub():
    class B(bool):
        pass


print(t(bool_sub))
print(int.__repr__(True), int.__repr__(False), bool.__repr__(True), bool.__repr__(False))
print(-True, +True, ~True, abs(True), format(True, ""), format(True, "d"), format(True, ">5"))
print(t(lambda: format(True, "s")))
print(t(lambda: -"a"), t(lambda: ~1.5), t(lambda: -[1]))


# 2. int subclass (small and bigint)
class I(int):
    def __neg__(self):
        return "Ineg"

    def __pos__(self):
        return "Ipos"

    def __invert__(self):
        return "Iinv"

    def __abs__(self):
        return "Iabs"

    def __add__(self, o):
        return f"Iadd({int(self)},{o})"

    def __radd__(self, o):
        return f"Iradd({o},{int(self)})"

    def __mul__(self, o):
        return f"Imul({int(self)},{o})"

    def __rmul__(self, o):
        return f"Irmul({o},{int(self)})"

    def __mod__(self, o):
        return f"Imod({int(self)},{o})"

    def __rmod__(self, o):
        return f"Irmod({o},{int(self)})"

    def __eq__(self, o):
        return f"Ieq({int(self)},{o})"

    def __lt__(self, o):
        return f"Ilt({int(self)},{o})"

    def __gt__(self, o):
        return f"Igt({int(self)},{o})"

    def __format__(self, spec):
        return f"Ifmt({spec})"


i = I(3)
bi = I(10**25 + 3)
print(-i, +i, ~i, abs(i), -bi, +bi, ~bi, abs(bi))
print(i + 1, 1 + i, True + i, 1.5 + i, (1 + 0j) + i)
print(i * 2, 2 * i, "a" * i, i % 2, 2 % i, "%s" % i)
print(i == 3, 3 == i, 3.0 == i, i != 3, i != 4, i != "a", i < 5, 1 < i, 1.0 < i)
print(format(i, ""), format(i, "04d"), f"{i:x}", int.__repr__(i), int.__repr__(bi))


class IPlain(int):
    pass


print(-IPlain(3), +IPlain(3), ~IPlain(3), abs(IPlain(-3)), -IPlain(10**25), ~IPlain(10**25))
print(IPlain(3) * "ab", "ab" * IPlain(3), t(lambda: "ab" * IPlain(10**25)))


# 3. float subclass
class F(float):
    def __neg__(self):
        return "Fneg"

    def __pos__(self):
        return "Fpos"

    def __invert__(self):
        return "Finv"

    def __abs__(self):
        return "Fabs"

    def __add__(self, o):
        return f"Fadd({float(self)},{o})"

    def __radd__(self, o):
        return f"Fradd({o},{float(self)})"

    def __eq__(self, o):
        return f"Feq({float(self)},{o})"

    def __lt__(self, o):
        return f"Flt({float(self)},{o})"

    def __gt__(self, o):
        return f"Fgt({float(self)},{o})"

    def __index__(self):
        return 2

    def __format__(self, spec):
        return f"Ffmt({spec})"


fl = F(1.5)
print(-fl, +fl, ~fl, abs(fl), fl + 1, 1 + fl, 1.0 + fl, (1 + 0j) + fl)
print(fl == 1.5, 1.5 == fl, 1 == fl, fl != 1.5, fl != "x", fl < 2.0, 1.0 < fl, 1 < fl)
print(hex(fl), oct(fl), bin(fl), [10, 20, 30][fl], "ab" * fl, list(range(fl)), bytes([fl]), bytes(fl))
print(format(fl, ""), format(fl, ".2f"), f"{fl:x}", float.__repr__(fl))


class FNI(float):
    def __radd__(self, o):
        return NotImplemented


print(t(lambda: 2 + FNI(1.0)), FNI(1.0) + 2)


# 4. str subclass
class S(str):
    def __neg__(self):
        return "Sneg"

    def __pos__(self):
        return "Spos"

    def __invert__(self):
        return "Sinv"

    def __abs__(self):
        return "Sabs"

    def __add__(self, o):
        return f"Sadd({str(self)},{o})"

    def __radd__(self, o):
        return f"Sradd({o},{str(self)})"

    def __mul__(self, o):
        return f"Smul({str(self)},{o})"

    def __rmul__(self, o):
        return f"Srmul({o},{str(self)})"

    def __mod__(self, o):
        return f"Smod({str(self)},{o})"

    def __rmod__(self, o):
        return f"Srmod({o},{str(self)})"

    def __eq__(self, o):
        return f"Seq({str(self)},{o})"

    def __lt__(self, o):
        return f"Slt({str(self)},{o})"

    def __gt__(self, o):
        return f"Sgt({str(self)},{o})"

    def __index__(self):
        return 1

    def __format__(self, spec):
        return f"Sfmt({spec})"


s = S("ab")
print(-s, +s, ~s, abs(s), s + "c", "c" + s, s * 2, 2 * s, s % 1, "%s" % s)
def et(f):
    try:
        return f()
    except Exception as e:
        return type(e).__name__


print(et(lambda: b"%s" % s))
print(s == "ab", "ab" == s, s != "ab", s < "cd", "aa" < s)
print(hex(s), [10, 20, 30][s], bytes([s]), list(range(s)))
print(format(s, ""), format(s, ">5"), f"{s:z}", str.__repr__(s), str.__str__(s), str.__repr__("a'b"))


class SNI(str):
    def __add__(self, o):
        return NotImplemented

    def __mod__(self, o):
        return NotImplemented


print(t(lambda: SNI("a") + "b"), t(lambda: SNI("a") % 1))


class I2(int):
    def __format__(self, spec):
        return "I2:" + super().__format__(spec)


class S2(str):
    def __format__(self, spec):
        return "S2:" + super().__format__(spec)


print(format(I2(7), "03d"), format(I2(7), ""), format(S2("hi"), ">4"), format(S2("hi"), ""))


# 5. tuple subclass
class T(tuple):
    def __neg__(self):
        return "Tneg"

    def __pos__(self):
        return "Tpos"

    def __invert__(self):
        return "Tinv"

    def __abs__(self):
        return "Tabs"

    def __add__(self, o):
        return f"Tadd({tuple(self)},{o})"

    def __radd__(self, o):
        return f"Tradd({o},{tuple(self)})"

    def __eq__(self, o):
        return f"Teq({tuple(self)},{o})"

    def __lt__(self, o):
        return f"Tlt({tuple(self)},{o})"

    def __gt__(self, o):
        return f"Tgt({tuple(self)},{o})"

    def __index__(self):
        return 1

    def __format__(self, spec):
        return f"Tfmt({spec})"


tp = T((1, 2))
print(-tp, +tp, ~tp, abs(tp), tp + (3,), (3,) + tp, tp * 2, 2 * tp)
print(tp == (1, 2), (1, 2) == tp, tp != (1, 2), tp < (2,), (0,) < tp)
print(hex(tp), [10, 20, 30][tp], "x" * tp, bytes([tp]), bytes(tp))
print(format(tp, ""), format(tp, "x"), tuple.__repr__(tp))


# 6. complex subclass
class C(complex):
    def __neg__(self):
        return "Cneg"

    def __pos__(self):
        return "Cpos"

    def __invert__(self):
        return "Cinv"

    def __abs__(self):
        return "Cabs"

    def __add__(self, o):
        return f"Cadd({complex(self)},{o})"

    def __radd__(self, o):
        return f"Cradd({o},{complex(self)})"

    def __eq__(self, o):
        return f"Ceq({complex(self)},{o})"

    def __lt__(self, o):
        return f"Clt({complex(self)},{o})"

    def __gt__(self, o):
        return f"Cgt({complex(self)},{o})"

    def __index__(self):
        return 2

    def __format__(self, spec):
        return f"Cfmt({spec})"


c = C(1, 2)
print(-c, +c, ~c, abs(c), c + 1, 1 + c, (1 + 2j) + c)
print(c == 1 + 2j, (1 + 2j) == c, c != 1 + 2j, c != "a", c < 5, 5 < c)
print(hex(c), [10, 20, 30][c], "ab" * c, bytes([c]))
print(format(c, ""), format(c, ".1f"), complex.__repr__(c), complex.__repr__(1 + 2j))


class CPlain(complex):
    pass


print(-CPlain(0, 0), format(CPlain(-1, -3), ".1f"))


# 7. __slots__ mangling & enforcement, builtin subclass __dict__, Exception & ExceptionGroup
class SlottedStr(str):
    __slots__ = ("__p", "q")


ss = SlottedStr("x")


def w3():
    ss._SlottedStr__p = 1
    ss.q = 2
    return ss._SlottedStr__p, ss.q


def w4():
    ss.zz = 1


print(w3(), t(w4), t(lambda: ss.__dict__))


class N:
    __slots__ = ("a", "__dict__")


n = N()
n.a = 1
n.c = 2
print(n.a, n.__dict__, n.__getstate__())
import copy
n2 = copy.copy(n)
print(n2.a, n2.c, n2.__dict__)

for base in (int, bytes):
    print(base.__name__, t(lambda b=base: type("Bad", (b,), {"__slots__": ("a",)})))


class SlottedTuple(tuple):
    __slots__ = ("tag",)


st = SlottedTuple((1, 2))
st.tag = "ok"
print("tuple", st, st.tag, t(lambda: setattr(st, "zz", 1)))


class L1(list):
    pass


l = L1([1])
l.k = 5
print(l.__dict__, repr(l), list.__repr__(l))


class E(Exception):
    def __init__(self, a, b):
        super().__init__(a)
        self.b = b


e = E(1, 2)
print(e.__dict__, e.args)
e.args = (9,)
print(e.args, e.__dict__)
print(t(lambda: ExceptionGroup("m", [ValueError(1)], x=1)))
print(ExceptionGroup("m", [ValueError(1)]))
