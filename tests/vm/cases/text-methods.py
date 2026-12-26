# Classes from int, str, list and float that name another class's text methods, and enums.
import enum
class E(enum.IntEnum): A = 2
class F(enum.IntFlag): X = 1; Y = 2
class S(enum.StrEnum): Q = "q"
print(E.A, str(E.A), repr(E.A), f"{E.A}", format(E.A), "%s %d" % (E.A, E.A), F.X, F.X | F.Y, repr(F.X | F.Y), S.Q, repr(S.Q), [E.A], {E.A: 1})
class I(int):
    def __repr__(self): return "I!"
class T(str):
    def __repr__(self): return "T!"
    def __str__(self): return "T?"
class L(list):
    def __repr__(self): return "L!"
class FL(float):
    def __repr__(self): return "FL!"
print(int.__repr__(I(5)), I(5), str(I(5)), int.__str__(I(5)), str.__repr__(T("a")), str.__str__(T("a")), list.__repr__(L([1])), L([1]), float.__repr__(FL(1.5)), object.__str__(I(5)), dict.__repr__({1: I(3)}))
import enum
class E(enum.IntEnum): A = 2
print(E.__str__(E.A), int.__repr__(E.A), E.__str__ is int.__repr__)
class J(int):
    __str__ = int.__repr__
    def __repr__(self): return "J!"
print(str(J(3)), J(3).__str__(), "%s" % J(3), f"{J(3)}")
