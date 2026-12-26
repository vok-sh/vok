# Attributes of classes made from C classes: Python properties, C setters, and __dict__.
import array, _io, datetime
class A(array.array):
    @property
    def p(self): return self.q * 2
    @p.setter
    def p(self, v): self.q = v
    typecode = property(lambda s: "mine")
a = A("i", [1]); a.p = 4; print(a.p, a.q, a.typecode, a.__dict__); a.z = 1; print(a.z); del a.z; print(hasattr(a, "z"))
class B(_io.BytesIO):
    @property
    def closed(self): return super().closed
    def __setattr__(self, k, v): super().__setattr__(k, (k, v))
b = B(b"x"); b.w = 3; print(b.w, b.closed); b.close(); print(b.closed)
import array
class A(array.array):
    def f(self, v): self.q = v
a = A("i", [1]); a.q = 1; print(a.__dict__)
a.f(3); print(a.__dict__)
