# Built-in slot wrappers keep their identity across lookups so functools.total_ordering sees inherited object methods.
from functools import total_ordering


@total_ordering
class Box:
    def __init__(self, n):
        self.n = n

    def __eq__(self, other):
        if not isinstance(other, Box):
            return NotImplemented
        return self.n == other.n

    def __lt__(self, other):
        if not isinstance(other, Box):
            return NotImplemented
        return self.n < other.n


class Empty:
    pass


print(object.__ge__ is object.__ge__, Empty.__ge__ is object.__ge__, Box.__lt__ is not object.__lt__)
a, b, c = Box(1), Box(2), Box(2)
print(a < b, a <= b, b <= c, b > a, b >= a, b >= c, a >= b)
