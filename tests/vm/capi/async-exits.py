# Every way out of an async with statement awaits its exit once.
class L:
    def __enter__(self): print('enter')
    def __exit__(self, *a): print('exit')
import asyncio
class AM:
    def __init__(self, n, swallow=False): self.n = n; self.s = swallow
    async def __aenter__(self): await asyncio.sleep(0); print("aenter", self.n); return self
    async def __aexit__(self, t, v, tb): await asyncio.sleep(0); print("aexit", self.n, t and t.__name__); return self.s
async def one():
    async with AM(1), AM(2): return "one"
async def two():
    for i in range(3):
        async with AM(i):
            if i == 0: continue
            break
    return "two"
async def three():
    async with AM(3, True): raise ValueError
    return "three"
async def agen():
    async with AM(4):
        yield 1
        yield 2
async def four():
    async for x in agen():
        with L(): print("item", x)
    async with AM(5) as a:
        try: return a.n
        finally: print("finally")
async def main():
    for f in (one, two, three, four): print(await f())
asyncio.run(main())
