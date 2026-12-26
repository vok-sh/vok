# ModuleType subclass __getattr__ in from-import/star/__import__, callable staticmethod and value subclasses,
# inherited __class_getitem__, UnionType subscription, with-statement exception context cleanup, and del inside class bodies.
import sys, types, typing, weakref, contextlib

# 1. ModuleType subclass __getattr__ with from-import, star-import and __import__ on a package.
class AutoMod(types.ModuleType):
    def __getattr__(self, name):
        if name == "ALPHA": return 101
        if name == "__all__": return ["ALPHA", "BETA"]
        if name == "BETA": return 202
        raise AttributeError(name)

m = AutoMod("vm_test_automod")
m.__path__ = []
sys.modules["vm_test_automod"] = m
from vm_test_automod import ALPHA
print("auto-from:", ALPHA)
imp = __import__("vm_test_automod", fromlist=["ALPHA"])
print("auto-import:", imp is m, imp.ALPHA)
ns = {}
exec("from vm_test_automod import *", ns)
print("auto-star:", ns["ALPHA"], ns["BETA"])
try:
    from vm_test_automod import MISSING
except ImportError as e:
    print("auto-missing:", type(e).__name__, "MISSING" in str(e))

# Both instance dict __getattr__ and class __getattr__ on a ModuleType subclass.
class HybridMod(types.ModuleType):
    def __getattr__(self, name):
        if name == "FROM_CLASS": return "cls"
        raise AttributeError(name)

hm = HybridMod("vm_test_hybrid")
def _mod_getattr(name):
    if name == "FROM_DICT": return "dict"
    raise AttributeError(name)
hm.__dict__["__getattr__"] = _mod_getattr
sys.modules["vm_test_hybrid"] = hm
from vm_test_hybrid import FROM_DICT, FROM_CLASS
print("hybrid:", FROM_DICT, FROM_CLASS)

# 2. Callable staticmethod (Python 3.10+) and callable value subclass.
class WithStatic:
    @staticmethod
    def mul(x, y=2):
        return x * y
    checked = (callable(mul), mul(3, 4), mul(5))

print("static:", WithStatic.checked, callable(staticmethod(123)))
try:
    staticmethod(123)()
except TypeError as e:
    print("static-err:", type(e).__name__)

class CallableStr(str):
    def __call__(self, suffix):
        return f"{self}:{suffix}"

cs = CallableStr("hi")
print("callable-str:", callable(cs), cs("ok"))

# 3. Inherited __class_getitem__ on built-in generic subclasses and UnionType[...].
T = typing.TypeVar("T")
K = typing.TypeVar("K")
V = typing.TypeVar("V")

class MyDict(dict): pass
class MyList(list): pass
class MyTuple(tuple): pass
class MySet(set): pass
class MyFrozen(frozenset): pass
class MyGroup(ExceptionGroup): pass
class MyRef(weakref.ref): pass

print("generics:", MyDict[K, V], MyList[T], MyTuple[T, ...], MySet[T], MyFrozen[T], MyGroup[ValueError], MyRef[int], type[int])
try:
    int[str]
except TypeError as e:
    print("int-sub:", type(e).__name__)

U = list[T] | tuple[T]
print("union-sub:", U[int], (list[T] | list[int])[int])
try:
    (int | str)[int]
except TypeError as e:
    print("union-err:", type(e).__name__)

# 4. with-statement exception context cleanup.
with contextlib.suppress(ValueError):
    raise ValueError("suppressed")
try:
    raise RuntimeError("later")
except RuntimeError as e:
    print("suppress-ctx:", e.__context__)

try:
    raise KeyError("outer")
except KeyError as outer:
    with contextlib.suppress(ValueError):
        raise ValueError("inner")
    try:
        raise RuntimeError("after-inner")
    except RuntimeError as e:
        print("outer-ctx:", type(e.__context__).__name__, e.__context__ is outer)

class RaisingExit:
    def __enter__(self): return self
    def __exit__(self, tp, val, tb):
        raise TypeError("from-exit")

try:
    with RaisingExit():
        raise ValueError("from-body")
except TypeError as e:
    print("exit-ctx:", type(e.__context__).__name__)

# 5. del inside class bodies (plain namespace, __prepare__ dict, and custom mapping __delitem__).
class PlainDel:
    def _helper(self): return 7
    run = _helper
    del _helper

print("plain-del:", hasattr(PlainDel, "_helper"), PlainDel().run())

class DictMeta(type):
    @classmethod
    def __prepare__(mcls, name, bases):
        return {}

class DictDel(metaclass=DictMeta):
    x = 1
    y = x + 2
    del x

print("dict-del:", hasattr(DictDel, "x"), DictDel.y)

deleted_keys = []
class TrackDict(dict):
    def __delitem__(self, k):
        deleted_keys.append(k)
        super().__delitem__(k)

class TrackMeta(type):
    @classmethod
    def __prepare__(mcls, name, bases):
        return TrackDict()

class TrackDel(metaclass=TrackMeta):
    temp = 9
    kept = temp + 1
    del temp

print("track-del:", deleted_keys, hasattr(TrackDel, "temp"), TrackDel.kept)

try:
    class TrackMissing(metaclass=TrackMeta):
        del absent_key
except NameError as e:
    print("track-missing:", type(e).__name__)

try:
    class MissingDel:
        del nonexistent
except NameError as e:
    print("missing-del:", type(e).__name__)
