# Every method of bytes and bytearray on bytes of each kind: pieces of one byte, needles, and bytes that are no UTF-8. Two
# byte values here, as the runs with a collection at each allocation take it too; bytes_pieces_all.long.py has the others.
import hashlib
def t(f, *a):
    try: r = f(*a)
    except Exception as e: return type(e).__name__
    return (type(r).__name__, r, [type(x).__name__ for x in r] if isinstance(r, (list, tuple)) else 0)
def sweep(codes):
    h = hashlib.md5(); n = 0
    for kind in (bytes, bytearray):
        for c in codes:
            x = bytes([c]); values = [kind(v) for v in (x, x + b"a", b"a" + x, x + b"," + x, b" " + x + b"\n", x * 3, b"\xc3" + x, x + b"\xa9=" + x)]
            for v in values:
                for name in ("upper", "lower", "title", "swapcase", "capitalize", "splitlines", "isdigit",
                             "isupper", "islower", "istitle", "isascii", "hex"):
                    h.update(repr(t(getattr(v, name))).encode()); n += 1
                for name in ("partition", "rpartition", "split", "rsplit", "strip", "lstrip", "rstrip", "find", "rfind", "count", "index", "rindex", "startswith", "endswith", "removeprefix", "removesuffix", "join"):
                    for arg in (x, b"a", b",", b"\xa9") + (() if name == "rsplit" else (x + x,)):
                        h.update(repr(t(getattr(v, name), [arg, arg] if name == "join" else arg)).encode()); n += 1
                for f in (lambda: v.replace(x, b"\xfe"), lambda: v.replace(b"a", x), lambda: v.center(7, x), lambda: v.ljust(5, x), lambda: v.rjust(5, x), lambda: v.zfill(6), lambda: v[0:1], lambda: v[-1:], lambda: v[::-1],
                          lambda: v.find(c), lambda: v.count(c), lambda: v.translate(None, x), lambda: v + x, lambda: x in v, lambda: c in v, lambda: v.split(x, 1), lambda: v.splitlines(True)):
                    h.update(repr(t(f)).encode()); n += 1
        print(kind.__name__, n, h.hexdigest())
if __name__ == "__main__":
    print(b"\x81=\xa9".partition(b"="), b"\xffa\xff".split(b"a"), b"\x80,".rpartition(b","), bytearray(b"\xe9 \xe9").split())
    print(b"a\tb".expandtabs(4), bytearray(b"a\tb").expandtabs(), b"Ab Cd".istitle(), b"ab".istitle(), b" \x80 a ".split(), b"\x80".strip())
    sweep((32, 195))
