# Functions, classes and methods have their docstrings, without the shared indentation.
def a():
    "multi"
    return 1
def b(): "one"; return 1
def c(): "only"
class K:
    "kd"
    def m(self):
        """md"""
class K1: "k1"
class K2: "k2"; x = 1
print(a.__doc__, b.__doc__, c.__doc__, K.__doc__, K.m.__doc__, K1.__doc__, K2.__doc__)
def d():
    """First.

        deep
      shallow
	tab
    """
print(repr(d.__doc__)); d.__doc__ = "new"; print(d.__doc__); f = lambda: 1; print(f.__doc__)
class Z:
    """  Zed

    more
    """
    def __init_subclass__(cls): "is"
    async def co(self): "co doc"; return 1
    def ge(self): """ge doc"""; yield 1
print(repr(Z.__doc__), Z.__dict__["__init_subclass__"].__doc__, type(Z.__dict__["__init_subclass__"]).__name__, Z.co.__doc__, Z().ge.__doc__)
def g(): b"no"
def h(): f"no {1}"
def i(): "a" "b"
print(g.__doc__, h.__doc__, i.__doc__)
class A:
    def g(self): "gd"; return 1
    @property
    def w(self): "wd"; return 1
print(A.g.__doc__, A.w.__doc__, A.w.fget.__doc__)
class S:
    def __init_subclass__(cls, **k): super().__init_subclass__(**k); print("sub", cls.__name__)
class T(S):
    def __init_subclass__(cls, **k): super().__init_subclass__(**k); print("subT", cls.__name__)
class U(T): pass
