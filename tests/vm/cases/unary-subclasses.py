from collections import Counter

c = Counter(a=2, b=-3, c=0)
print("pos:", sorted((+c).items()))
print("neg:", sorted((-c).items()))

class MyList(list):
    def __neg__(self): return [-x for x in self]
    def __pos__(self): return [abs(x) for x in self]
    def __invert__(self): return list(reversed(self))

ml = MyList([1, -2, 3])
print("list:", -ml, +ml, ~ml)

class MyTuple(tuple):
    def __neg__(self): return tuple(-x for x in self)

print("tuple:", -MyTuple((1, -2)))

for x in ({}, [], ()):
    try:
        +x
    except TypeError as e:
        print("err:", type(x).__name__, str(e))
