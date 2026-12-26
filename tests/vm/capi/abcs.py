# The ABCs of collections.abc and runtime protocols on built-in values.
from collections.abc import *
import collections.abc as A
vals = dict(int=1, float=1.5, str="a", bytes=b"a", list=[], tuple=(), dict={}, set=set(), fs=frozenset(), range=range(1), none=None, fn=lambda: 1, gen=(i for i in ()), ba=bytearray(), mv=memoryview(b""), ell=..., bool=True, type=int, it=iter([]), keys={}.keys(), vals={}.values(), items={}.items())
for n, v in vals.items(): print(n, [a for a in A.__all__ if isinstance(v, getattr(A, a))])
from typing import Annotated
m = (1, 2); print(Annotated[int, *m], [*m, *m][0])
d = {(1, 2, 3): 4}; print(d[1, *m[1:], 3])
import functools
def part(is_method): return functools.partialmethod if is_method else functools.partial
class W:
    @functools.wraps(print)
    def x(self): return 1
print(W.x.__name__)
class M(type): pass
class B(metaclass=M): pass
c = type("X", (B,), {}); print(type(c)); 
from typing import Protocol, runtime_checkable, SupportsFloat, SupportsInt, SupportsIndex, Sized, Iterable
@runtime_checkable
class HasItems(Protocol):
    def items(self): ...
import inspect, typing
print(isinstance({}, HasItems), isinstance(1.5, SupportsFloat), isinstance(1, SupportsInt), isinstance("", HasItems), isinstance(1, SupportsIndex))
print(typing._get_protocol_attrs(HasItems), HasItems.__protocol_attrs__, HasItems._is_runtime_protocol)
print("items" in dict.__dict__, "__float__" in float.__dict__, issubclass(dict, HasItems))
