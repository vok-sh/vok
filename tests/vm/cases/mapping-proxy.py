# types.MappingProxyType and Class.__dict__: live read-only views, views, merge, equality, and custom mappings.
from types import MappingProxyType


def t(f):
    try:
        return f()
    except Exception as e:
        return f"{type(e).__name__}: {e}"


d = {"a": 1}
m = MappingProxyType(d)
d["b"] = 2
print(m["b"], len(m), str(m), repr(m), isinstance(m, dict))


def w1():
    m["c"] = 3


def dl1():
    del m["a"]


def ior1():
    x = m
    x |= {"z": 1}
    return x


print(t(w1))
print(t(dl1))
print(t(ior1))
print(d)
print(m.copy(), m | {"z": 1}, {"z": 0} | m, m | MappingProxyType({"z": 9}))
d2 = {"k": 0}
d2 |= m
print(d2, dict(m), {**m, "z": 3})


def kwfn(**kw):
    return kw


print(kwfn(**m))
print(m == {"a": 1, "b": 2}, {"a": 1, "b": 2} == m, m == MappingProxyType({"a": 1, "b": 2}), m != {"a": 1})
print(list(m), list(reversed(m)), "a" in m, "z" in m, m.get("a"), m.get("missing", 42))
print(list(m.keys()), list(m.values()), list(m.items()))
print(t(lambda: hash(m)))
print(MappingProxyType(m)["b"])
print(t(lambda: MappingProxyType([1, 2])))


def sub_mp():
    class Sub(MappingProxyType):
        pass


print(t(sub_mp))


match m:
    case {"a": av, **rest}:
        print("match:", av, rest)


class A:
    x = 1


ad = A.__dict__
kview = ad.keys()
vview = ad.values()
iview = ad.items()
A.z = 99
print(type(ad).__name__, ad["x"], ad["z"], "z" in kview, 99 in vview, ("z", 99) in iview)


def w2():
    ad["y"] = 2


print(t(w2), hasattr(A, "y"))


class CustomMap:
    def __init__(self, data):
        self._d = data

    def __getitem__(self, k):
        return self._d[k]

    def __len__(self):
        return len(self._d)

    def __iter__(self):
        return iter(self._d)

    def keys(self):
        return self._d.keys()

    def values(self):
        return self._d.values()

    def items(self):
        return self._d.items()

    def get(self, k, default=None):
        return self._d.get(k, default)

    def copy(self):
        return dict(self._d)

    def __eq__(self, o):
        return isinstance(o, dict) and self._d == o


cm = MappingProxyType(CustomMap({"k": 7}))
print(cm["k"], len(cm), list(cm), dict(cm), cm.get("k"), cm.get("x", 5), cm.copy(), cm == {"k": 7})

from collections import defaultdict
dd = defaultdict(int)
mp_dd = MappingProxyType(dd)
print(mp_dd["missing"], dict(dd), mp_dd | {"z": 9})
dd2 = defaultdict(int, {"a": 1, "b": 2})
print(m == dd2, dd2 == m, m | defaultdict(int, {"z": 7}), defaultdict(int, {"z": 7}) | m)
