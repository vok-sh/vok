# __slots__ omits __dict__, rejects unlisted attributes, and keeps slotted names out of a subclass __dict__.
class Vec2:
    __slots__ = ("x", "y")

    def __init__(self, x, y):
        self.x = x
        self.y = y


class Vec3(Vec2):
    __slots__ = ("z",)

    def __init__(self, x, y, z):
        super().__init__(x, y)
        self.z = z


class FlexVec(Vec2):
    def __init__(self, x, y, label):
        super().__init__(x, y)
        self.label = label


class WithDict:
    __slots__ = ("a", "__dict__")

    def __init__(self, a):
        self.a = a


v2 = Vec2(3, 4)
print(hasattr(v2, "__dict__"), v2.x, v2.y)
try:
    v2.extra = 1
    print("no error")
except AttributeError:
    print("Vec2 AttributeError")

v3 = Vec3(1, 2, 3)
print(hasattr(v3, "__dict__"), v3.x, v3.y, v3.z)
try:
    v3.extra = 1
    print("no error")
except AttributeError:
    print("Vec3 AttributeError")

fv = FlexVec(5, 12, "hyp")
fv.extra = "ok"
print(hasattr(fv, "__dict__"), sorted(fv.__dict__.keys()), fv.x, fv.y)

wd = WithDict(7)
wd.b = 8
print(hasattr(wd, "__dict__"), sorted(wd.__dict__.keys()), wd.a, wd.b)

o = object()
print(hasattr(o, "__dict__"))
try:
    o.x = 1
    print("no error")
except AttributeError:
    print("object AttributeError")
