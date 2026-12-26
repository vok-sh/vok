# __slots__ private name mangling, value subclasses (dict/namedtuple), and BaseException.__dict__ without args.
import argparse
import collections
import copy
import functools
import pickle
import threading
import types


def tryset(o, name="foo"):
    try:
        setattr(o, name, 1)
        return getattr(o, name)
    except AttributeError:
        return "AttributeError"


class S:
    __slots__ = ("a",)


class T(S):
    pass


class E2(Exception):
    __slots__ = ()


class D(dict):
    pass


class DS(dict):
    __slots__ = ("q",)


P = collections.namedtuple("P", "x y")

for n, o in [
    ("Exception", Exception("x")),
    ("ValueError", ValueError()),
    ("KeyError", KeyError(1)),
    ("OSError", OSError(2, "x")),
    ("SimpleNamespace", types.SimpleNamespace()),
    ("partial", functools.partial(print)),
    ("module", types.ModuleType("m")),
    ("argparse", argparse.Namespace()),
    ("Thread", threading.Thread()),
    ("object", object()),
    ("S", S()),
    ("T", T()),
    ("E2", E2()),
    ("D", D()),
    ("DS", DS()),
    ("P", P(1, 2)),
    ("func", lambda: 1),
    ("StopIteration", StopIteration()),
    ("group", ExceptionGroup("g", [ValueError()])),
]:
    print(n, tryset(o), hasattr(o, "__dict__"))

try:
    raise ValueError("a")
except ValueError as e:
    e.add_note("n")
    e.extra = 5
    print(e.__notes__, e.__dict__)


class SD:
    __slots__ = ("a", "__dict__")


sd = SD()
sd.a = 1
sd.z = 2
c = copy.copy(sd)
print(c.a, c.z, sd.__getstate__())


class Q:
    __slots__ = ("a", "_b", "__c")

    def __init__(self):
        self.a = 1
        self.__c = 3


q = pickle.loads(pickle.dumps(Q()))
print(q.a, q._Q__c, Q().__getstate__())
