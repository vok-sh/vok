# The ABCs of collections.abc on built-in values.
from collections.abc import *
import collections.abc as A
vals = dict(int=1, float=1.5, str="a", bytes=b"a", list=[], tuple=(), dict={}, set=set(), fs=frozenset(), range=range(1), none=None, fn=lambda: 1, gen=(i for i in ()), ba=bytearray(), mv=memoryview(b""), ell=..., bool=True, type=int, it=iter([]), keys={}.keys(), vals={}.values(), items={}.items())
for n, v in vals.items(): print(n, [a for a in A.__all__ if isinstance(v, getattr(A, a))])
