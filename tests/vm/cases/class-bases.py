# __subclasses__ lists the classes below, and __bases__ can be given anew.
class A: k = "A"
class B: k = "B"; b = 1
class C(A): pass
class D(C): pass
c = D(); print(c.k, A.__subclasses__(), B.__subclasses__(), C.__subclasses__())
C.__bases__ = (B,); print(c.k, c.b, C.__mro__, D.__mro__, A.__subclasses__(), B.__subclasses__())
def show(f):
    try: print(f())
    except Exception as e: print(type(e).__name__, e)
show(lambda: setattr(C, "__bases__", (D,))); show(lambda: setattr(C, "__bases__", ())); show(lambda: setattr(C, "__bases__", 5)); show(lambda: setattr(C, "__bases__", (dict,))); show(lambda: setattr(C, "__bases__", (1,)))
class R:
    seen = []
    def __init_subclass__(cls): R.seen.append(cls.__name__)
class R1(R): pass
class R2(R): pass
class R3(R1): pass
def walk(c): return [c.__name__] + [n for s in c.__subclasses__() for n in walk(s)]
print(R.seen, walk(R))
C.__annotations__ = {"z": int}; print(C.__annotations__, "%subclasses" in vars(R), [k for k in dir(R) if "%" in k])
def loop(o):
    t = 0
    for i in range(3000): t += len(o.k)
    return t
class E(A): pass
e = E(); print(loop(e)); 
class LL: k = "long"
E.__bases__ = (LL,); print(loop(e))
