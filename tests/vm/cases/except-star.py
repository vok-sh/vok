# PEP 654: ExceptionGroup, split/subgroup, nested groups, and except*.
eg = ExceptionGroup("top", [ValueError(1), TypeError(2), KeyError(3)])
print(eg.message, len(eg.exceptions), str(eg))
print(isinstance(BaseExceptionGroup("b", [ValueError(1)]), ExceptionGroup))
try:
    ExceptionGroup("bad", [KeyboardInterrupt()])
except TypeError as e:
    print("bad-eg:", type(e).__name__)

m, r = eg.split(ValueError)
print("split-m:", str(m), [type(x).__name__ for x in m.exceptions])
print("split-r:", str(r), [type(x).__name__ for x in r.exceptions])
sub = eg.subgroup(lambda e: isinstance(e, (TypeError, KeyError)))
print("sub:", str(sub), [type(x).__name__ for x in sub.exceptions])

# Single non-group exception matched vs unmatched.
try:
    raise ValueError("one")
except* ValueError as e:
    print("single:", type(e).__name__, e.message, [str(x) for x in e.exceptions])

try:
    try:
        raise KeyError("k")
    except* ValueError as e:
        print("wrong")
except KeyError as e:
    print("unmatched-single:", type(e).__name__, e.args)

# Multiple except* clauses and nested groups with unmatched rest re-raised.
nested = ExceptionGroup(
    "outer",
    [
        ValueError("v1"),
        ExceptionGroup("inner", [ValueError("v2"), TypeError("t1"), KeyError("k1")]),
        RuntimeError("r1"),
    ],
)

caught = []
try:
    try:
        raise nested
    except* ValueError as e:
        caught.append(("V", e.message, len(e.exceptions), type(e.exceptions[1]).__name__, len(e.exceptions[1].exceptions)))
    except* TypeError as e:
        caught.append(("T", e.message, len(e.exceptions), e.exceptions[0].message, len(e.exceptions[0].exceptions)))
    finally:
        caught.append("finally")
except ExceptionGroup as rest:
    caught.append(("REST", rest.message, len(rest.exceptions), rest.exceptions[0].message, type(rest.exceptions[1]).__name__))
print("nested:", caught)

# else runs when no exception is raised.
seen = []
try:
    seen.append("body")
except* ValueError:
    seen.append("never")
else:
    seen.append("else")
finally:
    seen.append("fin")
print("else:", seen)

# Raising inside an except* handler still runs later clauses and raises a combined group.
log = []
try:
    try:
        raise ExceptionGroup("g", [ValueError("v"), TypeError("t"), KeyError("k")])
    except* ValueError:
        log.append("V")
        raise RuntimeError("from-V")
    except* TypeError:
        log.append("T")
except ExceptionGroup as e:
    log.append(("out", [type(x).__name__ for x in e.exceptions]))
print("raise-in-handler:", log)

# Catching ExceptionGroup with except* raises TypeError.
try:
    try:
        raise ValueError("x")
    except* ExceptionGroup:
        pass
except TypeError:
    print("no-eg-star")

# Bare raise inside except* merges matched part back into the original group.
try:
    try:
        raise ExceptionGroup("g", [ValueError("1"), TypeError("2")])
    except* ValueError:
        raise
except ExceptionGroup as e:
    print("bare-raise-group:", e.message, [type(x).__name__ for x in e.exceptions], isinstance(e, Exception))

try:
    try:
        raise ValueError("bare")
    except* ValueError:
        raise
except ExceptionGroup as e:
    print("bare-raise-single:", e.message, [type(x).__name__ for x in e.exceptions])

# Subclass with derive keeps its type in split, subgroup, and except*.
class TaggedGroup(ExceptionGroup):
    def __new__(cls, message, excs, tag="t"):
        obj = super().__new__(cls, message, excs)
        obj.tag = tag
        return obj
    def derive(self, excs):
        return TaggedGroup(self.message, excs, self.tag)

tm, tr = TaggedGroup("m", [ValueError(1), KeyError(2)], "x").split(KeyError)
print("derive-split:", type(tm).__name__, tm.tag, type(tr).__name__, tr.tag)
try:
    try:
        raise TaggedGroup("m", [ValueError(1), KeyError(2)], "y")
    except* KeyError as e:
        print("derive-star:", type(e).__name__, e.tag, [type(x).__name__ for x in e.exceptions])
except TaggedGroup as e:
    print("derive-rest:", type(e).__name__, e.tag, [type(x).__name__ for x in e.exceptions])
