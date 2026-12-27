# Runtime typing protocols, Annotated unpacking, functools.wraps and metaclass subclasses.
from typing import Annotated, Protocol, runtime_checkable, SupportsFloat, SupportsInt, SupportsIndex
import functools, typing
m = (1, 2); print(Annotated[int, *m], [*m, *m][0])
d = {(1, 2, 3): 4}; print(d[1, *m[1:], 3])
def part(is_method): return functools.partialmethod if is_method else functools.partial
class W:
    @functools.wraps(print)
    def x(self): return 1
print(W.x.__name__)
class M(type): pass
class B(metaclass=M): pass
c = type("X", (B,), {}); print(type(c))
@runtime_checkable
class HasItems(Protocol):
    def items(self): ...
print(isinstance({}, HasItems), isinstance(1.5, SupportsFloat), isinstance(1, SupportsInt), isinstance("", HasItems), isinstance(1, SupportsIndex))
print(typing._get_protocol_attrs(HasItems), HasItems.__protocol_attrs__, HasItems._is_runtime_protocol)
print("items" in dict.__dict__, "__float__" in float.__dict__, issubclass(dict, HasItems))
