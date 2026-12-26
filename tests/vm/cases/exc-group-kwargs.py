class Sub(ExceptionGroup):
    pass

class WithNew(ExceptionGroup):
    def __new__(cls, msg, excs, code=0):
        obj = super().__new__(cls, msg, excs)
        obj.code = code
        return obj

class WithBoth(ExceptionGroup):
    def __new__(cls, msg, excs, code=0):
        obj = super().__new__(cls, msg, excs)
        obj.code = code
        return obj
    def __init__(self, msg, excs, code=0):
        super().__init__(msg, excs)

for cls in (ExceptionGroup, Sub, WithNew):
    try:
        cls("m", [ValueError(1)], code=1)
        print(cls.__name__, "unexpected ok")
    except TypeError as e:
        print(cls.__name__, type(e).__name__, str(e))

w = WithBoth("m", [ValueError(1)], code=7)
print("WithBoth:", w.message, w.code, len(w.exceptions))
