# NamedTuple classes and field metadata.
from typing import NamedTuple
class P(NamedTuple):
    "doc"
    a: int
    b: str = "x"
    def both(self): return (self.a, self.b)
p = P(1); print(p, p.both(), P._fields, P._field_defaults, P.__annotations__, P.__doc__, p._replace(b="q"), p._asdict(), P.a.__doc__)
Q = NamedTuple("Q", [("m", int)]); print(Q(3), Q.__annotations__)
