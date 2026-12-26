# NamedTuple and TypedDict classes, and a pattern with ranges past U+FFFF.
from typing import NamedTuple
class P(NamedTuple):
    "doc"
    a: int
    b: str = "x"
    def both(self): return (self.a, self.b)
p = P(1); print(p, p.both(), P._fields, P._field_defaults, P.__annotations__, P.__doc__, p._replace(b="q"), p._asdict(), P.a.__doc__)
Q = NamedTuple("Q", [("m", int)]); print(Q(3), Q.__annotations__)
import re
print(re.findall("[^\x09\x0A\x0D\x20-\x7E\x85\xA0-\uD7FF\uE000-\uFFFD\U00010000-\U0010ffff]", "ok\x01\U0001F600\x7f"), re.findall("[\U00010000-\U0010ffff]+", "a\U0001F600\U00012345b"))
import re
s = "ok\x01\U0001F600\x7f"
for p in ("[^\\U00010000-\\U0010ffff]", "[^\x20-\x7e\\U00010000-\\U0010ffff]", "[^a\\U0001F600]", "[^\\uE000-\\uFFFD]", "[\\U0001F600]", "[^\x20-\uD7FF\\uE000-\\uFFFD\\U00010000-\\U0010ffff]", "(?i)[^A-Z\\U00010000-\\U0010ffff]"):
    try: print(p.encode("unicode_escape"), [m.span() for m in re.finditer(p, s)], [ascii(x) for x in re.findall(p, s)])
    except Exception as e: print(type(e).__name__, e)
