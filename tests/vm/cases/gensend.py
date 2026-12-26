def count(n):
    i = 0
    while i < n:
        got = yield i
        if got is not None:
            i = got
        else:
            i += 1
    return "done"


g = count(5)
print(next(g), next(g), g.send(3), next(g))
try:
    next(g)
except StopIteration as e:
    print("stop", e.value)


def guarded(log):
    try:
        for i in range(10):
            try:
                if i == 2:
                    continue
                if i == 4:
                    break
                yield i
            finally:
                log.append(i)
        yield "after"
    except ValueError as e:
        log.append("caught " + str(e))
        yield "handled"
    finally:
        log.append("closed")


log = []
print(list(guarded(log)), log)
log = []
h = guarded(log)
print(next(h), h.throw(ValueError("x")), log)
h.close()
print(log)


def delegate():
    r = yield from count(2)
    yield r
    yield from [7, 8]
    return (yield)


d = delegate()
print([next(d) for _ in range(6)])
try:
    d.send("sent")
except StopIteration as e:
    print("returned", e.value)


def pairs(xs):
    for x in xs:
        yield x, (yield x * 2) or 0


print(list(pairs([1, 2])))
print(sum(x for x in range(10) if x % 3), list(x + y for x in "ab" for y in "cd"))


def early():
    try:
        yield 1
        return 5
    finally:
        print("early finally")


print(list(early()))


class Tick:
    def __await__(self):
        yield


def run(c):
    try:
        while True:
            c.send(None)
    except StopIteration as e:
        return e.value


async def answer(x):
    await Tick()
    return x * 2


async def main():
    total = 0
    for v in [await answer(1), await answer(2)]:
        total += v

    async def agen():
        for i in range(3):
            await Tick()
            yield i

    items = [i async for i in agen()]
    return total, items


print(run(main()))


def delegate_list():
    yield from [1, 2, 3]


dl = delegate_list()
print("dl:", next(dl))
try:
    dl.send(9)
except AttributeError:
    print("dl: no send")


class CustomSub:
    def __iter__(self):
        return self
    def __next__(self):
        return 10
    def send(self, v):
        if v == 2:
            raise StopIteration("end-" + str(v))
        return v * 10


def delegate_custom():
    return (yield from CustomSub())


dc = delegate_custom()
print("dc:", next(dc), dc.send(3))
try:
    dc.send(2)
except StopIteration as e:
    print("dc stop:", e.value)


class CloseSub:
    def __init__(self, log):
        self.log = log
    def __iter__(self):
        return self
    def __next__(self):
        return "item"
    def throw(self, typ, val=None, tb=None):
        self.log.append("throw")
        return "from-throw"
    def close(self):
        self.log.append("close")


def delegate_close(log):
    try:
        yield from CloseSub(log)
    finally:
        log.append("outer-finally")


clog = []
gc = delegate_close(clog)
print("gc:", next(gc))
gc.close()
print("gc log:", clog)

tlog = []
gt = delegate_close(tlog)
print("gt:", next(gt), gt.throw(ValueError("boom")))
gt.close()
print("gt log:", tlog)

for it in [iter([]), iter(()), iter({}), iter({}.values()), iter({}.items()), iter(set()), iter(range(1))]:
    try:
        it + 1
    except TypeError as e:
        print("iter-err:", e)

print(
    type(iter([])).__name__,
    type(iter({})).__name__,
    type(iter(())).__name__,
    type(iter("a")).__name__,
    type(iter({1})).__name__,
    type(iter(range(2))).__name__,
    type(zip()).__name__,
    list(zip()),
)


