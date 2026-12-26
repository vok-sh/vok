# What a program believes that it wrote, read again: each way out of a with block, each way to write a file, and the modules
# that write through them. No error is not enough here: a lost byte says nothing (Path.write_text left an empty file).
import os, sys, tempfile, subprocess
d = tempfile.mkdtemp()
def cat(p): return subprocess.run(["cat", p], capture_output=True).stdout
def t(name, f):
    p = os.path.join(d, name.replace(" ", "_"))
    try: r = f(p)
    except BaseException as e: r = "raises %s: %s" % (type(e).__name__, str(e)[:90])
    sys.stdout.write("%s => %r\n" % (name, r)); sys.stdout.flush()
def case(f): t(f.__name__, f); return f
@case
def ret_nested(p):
    def g():
        with open(p, "w") as a:
            with open(p + "2", "w") as b: b.write("B"); a.write("A"); return 1
    g(); return cat(p), cat(p + "2")
@case
def ret_two_items(p):
    def g():
        with open(p, "w") as a, open(p + "2", "w") as b: a.write("A"); b.write("B"); return 1
    g(); return cat(p), cat(p + "2")
@case
def break_in_loop(p):
    for i in range(3):
        with open(p, "a") as f:
            f.write(str(i))
            if i == 1: break
    return cat(p)
@case
def continue_in_loop(p):
    for i in range(3):
        with open(p + str(i), "w") as f: f.write(str(i)); continue
    return [cat(p + str(i)) for i in range(3)]
@case
def raise_out(p):
    try:
        with open(p, "w") as f: f.write("x"); raise ValueError
    except ValueError: pass
    return cat(p)
@case
def with_in_try_finally(p):
    def g():
        try:
            with open(p, "w") as f: f.write("x"); return 1
        finally: open(p + "f", "w").close()
    g(); return cat(p), os.path.exists(p + "f")
@case
def generator_with(p):
    def g():
        with open(p, "w") as f:
            for i in range(3): f.write(str(i)); yield i
    r = list(g()); return r, cat(p)
@case
def generator_closed(p):
    def g():
        with open(p, "w") as f:
            for i in range(3): f.write(str(i)); yield i
    x = g(); next(x); next(x); x.close(); return cat(p)
@case
def async_with_return(p):
    import asyncio
    log = []
    class C:
        async def __aenter__(self): log.append("in")
        async def __aexit__(self, *a): log.append("out")
    async def m():
        async with C(): return 1
    asyncio.run(m()); return log
@case
def exit_swallows(p):
    class C:
        def __enter__(self): return self
        def __exit__(self, *a): return True
    def g():
        with C(): raise KeyError
        return "after"
    return g()
@case
def flush_then_read(p):
    f = open(p, "w"); f.write("abc"); f.flush(); r = cat(p); f.write("def"); f.close(); return r, cat(p)
@case
def big_text(p):
    with open(p, "w") as f:
        for i in range(20000): f.write("line %d\n" % i)
    b = cat(p); return len(b), b[-11:]
@case
def big_bytes(p):
    with open(p, "wb") as f: f.write(bytes(range(256)) * 4096)
    b = cat(p); return len(b), b[:256] == bytes(range(256))
@case
def seek_write(p):
    with open(p, "w+b") as f: f.write(b"0123456789"); f.seek(3); f.write(b"XY"); f.seek(0); r = f.read()
    return r, cat(p)
@case
def append_plus(p):
    with open(p, "w") as f: f.write("a\n")
    with open(p, "a+") as f: f.write("b\n"); f.seek(0); r = f.read()
    return r, cat(p)
@case
def truncate(p):
    with open(p, "w+") as f: f.write("abcdef"); f.truncate(3)
    return cat(p)
@case
def writelines(p):
    with open(p, "w") as f: f.writelines(["a\n", "b\n"])
    return cat(p)
@case
def newline_modes(p):
    with open(p, "w", newline="\r\n") as f: f.write("a\nb\n")
    return cat(p), open(p).read(), open(p, newline="").read()
@case
def encodings(p):
    out = []
    for e in ("utf-16", "latin-1", "utf-8-sig", "cp949"):
        try:
            with open(p, "w", encoding=e) as f: f.write("é" if e == "latin-1" else "한a")
            out.append((e, cat(p)))
        except Exception as x: out.append((e, type(x).__name__))
    return out
@case
def print_file(p):
    with open(p, "w") as f: print("a", 1, None, sep="|", end="!\n", file=f)
    return cat(p)
@case
def pathlib_all(p):
    from pathlib import Path
    q = Path(p); a = q.write_text("한", encoding="utf-8"); r = q.read_text(encoding="utf-8"); b = q.write_bytes(b"\0\1\xff"); return a, r, b, q.read_bytes(), cat(p)
@case
def json_file(p):
    import json
    with open(p, "w") as f: json.dump({"k": ["한", 1.5, None]}, f, indent=1)
    return cat(p), json.load(open(p))
@case
def csv_file(p):
    import csv
    with open(p, "w", newline="") as f: w = csv.DictWriter(f, ["a", "b"]); w.writeheader(); w.writerow({"a": 1, "b": "x,y"})
    return cat(p), list(csv.DictReader(open(p)))
@case
def gzip_file(p):
    import gzip
    with gzip.open(p, "wb") as f: f.write(b"hello" * 100)
    with gzip.open(p + "t", "wt") as f: f.write("text\n")
    return subprocess.run(["gzip", "-dc"], stdin=open(p, "rb"), capture_output=True).stdout == b"hello" * 100, gzip.open(p + "t", "rt").read()
@case
def zip_file(p):
    import zipfile
    with zipfile.ZipFile(p, "w", zipfile.ZIP_DEFLATED) as z: z.writestr("a.txt", "A" * 500); z.writestr("b", b"B")
    with zipfile.ZipFile(p) as z: return z.namelist(), len(z.read("a.txt")), z.testzip()
@case
def tar_file(p):
    import tarfile
    with open(p + "s", "w") as f: f.write("S")
    with tarfile.open(p, "w:gz") as z: z.add(p + "s", "s")
    return subprocess.run(["tar", "-xzOf", p, "s"], capture_output=True).stdout
@case
def sqlite_with(p):
    import sqlite3
    c = sqlite3.connect(p)
    def g():
        with c: c.execute("create table t(a)"); c.execute("insert into t values (1)"); return 1
    g(); c.close(); c = sqlite3.connect(p); return c.execute("select * from t").fetchall()
@case
def sqlite_rollback(p):
    import sqlite3
    c = sqlite3.connect(p); c.execute("create table t(a)"); c.commit()
    try:
        with c: c.execute("insert into t values (1)"); raise ValueError
    except ValueError: pass
    return c.execute("select count(*) from t").fetchall()
@case
def pickle_file(p):
    import pickle
    with open(p, "wb") as f: pickle.dump({"a": [1, (2, "한")], 3: b"x"}, f)
    with open(p, "rb") as f: return pickle.load(f)
@case
def shutil_copy(p):
    import shutil
    with open(p, "w") as f: f.write("x" * 100000)
    shutil.copyfile(p, p + "c"); shutil.copy2(p, p + "d"); shutil.move(p + "d", p + "e"); return len(cat(p + "c")), len(cat(p + "e"))
@case
def copyfileobj(p):
    import shutil, io
    with open(p, "wb") as f: shutil.copyfileobj(io.BytesIO(b"q" * 300000), f)
    return len(cat(p))
@case
def redirect_stdout(p):
    import contextlib, io
    s = io.StringIO()
    with contextlib.redirect_stdout(s): print("hidden")
    return s.getvalue()
@case
def tempfile_write(p):
    with tempfile.NamedTemporaryFile("w", delete=False) as f: f.write("t")
    with tempfile.SpooledTemporaryFile(max_size=10) as g: g.write(b"z" * 50); g.seek(0); n = len(g.read())
    return cat(f.name), n
@case
def logging_file(p):
    import logging
    h = logging.FileHandler(p); l = logging.getLogger("f"); l.addHandler(h); l.propagate = False; l.warning("w1"); l.error("e %s", 2); h.close(); return cat(p)
@case
def configparser_file(p):
    import configparser
    c = configparser.ConfigParser(); c["s"] = {"k": "v"}
    with open(p, "w") as f: c.write(f)
    return cat(p)
@case
def popen_stdin(p):
    q = subprocess.Popen(["sh", "-c", "cat > " + p], stdin=subprocess.PIPE, text=True)
    with q.stdin as f: f.write("piped")
    return q.wait(), cat(p)
@case
def lock_return(p):
    import threading
    l = threading.Lock()
    def g():
        with l: return 1
    g(); return l.locked()
@case
def int_edges(p): return [2**31, 2**32 + 1, -(2**40), 2**47 - 1, (2**46) + (2**46) - 1, 3 * 2**45, 255 << 30, 7**15, hash(2**40) == 2**40]
@case
def int_overflow(p):
    r = []
    for f in (lambda: 2**48, lambda: 2**47 + 2**47, lambda: (2**40) * (2**20), lambda: 1 << 60, lambda: -(2**50), lambda: int("9" * 20), lambda: sum([2**46] * 8), lambda: int.from_bytes(b"\xff" * 8, "big"), lambda: 10**16 // 7, lambda: 2**63 % 1000, lambda: int(1e17), lambda: 0xffffffffffffffff & 0xffff):
        try: r.append(f())
        except OverflowError: r.append("OverflowError")
    return r
@case
def floats(p): return 0.1 + 0.2, round(2.5), round(-1.255, 2), 1e16 + 1, 7 // -2, -7 % 3, 1e300 * 1e10, divmod(-7, 2), "%.3f" % 2.0005, f"{1234567.891:,.2f}", round(5e-324, 3)
@case
def strings(p): return "한글".encode(), "é".upper(), "ß".casefold(), "a\tb".expandtabs(4), "x".center(5, "*"), "%5.1f|%-4d|%+d" % (1.25, 3, 4), "a,b,,c".split(","), " a b ".split(), "abc"[::-1], "aXbX".rsplit("X", 1), b"\x80\xff"[0:1], bytes([200])[0]
