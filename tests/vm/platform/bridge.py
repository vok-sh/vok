# CPython's own C modules, called on the processor this runs on: each call switches to CPython's stack and back.
import array, asyncio, datetime, hashlib, json, os, sys, traceback
async def later(n):
    await asyncio.sleep(0)
    return n * 2
async def main(): return await asyncio.gather(*(later(n) for n in range(3)))
assert asyncio.run(main()) == [0, 2, 4]
assert hashlib.sha256(b"vok").hexdigest() == "625621ee848e06192e769a9b15b4da8ce3616206fb674404069b94d4a9715b15"
assert array.array("d", [1.5, 2.5]).tolist() == [1.5, 2.5]
assert datetime.date(2026, 12, 26).isoformat() == "2026-12-26"
assert sorted([3, 1, 2], key=lambda x: -x) == [3, 2, 1]
try: json.loads("[1,")
except ValueError as e: assert e.__traceback__.tb_lineno > 0 and "json" in "".join(traceback.format_exception(e))
if sys.platform == "linux": assert sys.implementation._multiarch == os.uname().machine + "-linux-gnu"
print("bridge ok")
