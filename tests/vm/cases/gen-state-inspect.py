import asyncio
import inspect

def g():
    yield inspect.getgeneratorstate(gen)
    yield 2

gen = g()
print("gen created:", inspect.getgeneratorstate(gen), gen.gi_running, gen.gi_suspended)
print("gen running:", next(gen))
print("gen suspended:", inspect.getgeneratorstate(gen), gen.gi_running, gen.gi_suspended)
print("gen next:", next(gen))
try:
    next(gen)
except StopIteration:
    pass
print("gen closed:", inspect.getgeneratorstate(gen), gen.gi_running, gen.gi_suspended)

async def co():
    return 42

c = co()
print("coro created:", inspect.getcoroutinestate(c), c.cr_running, c.cr_suspended)
print("coro result:", asyncio.run(c))
print("coro closed:", inspect.getcoroutinestate(c), c.cr_running, c.cr_suspended)
