# printf-style formatting of bytes and bytearray, and of str with every kind of value.
class B:
    def __bytes__(self): return b"made\xff"
def t(f):
    try: print(repr(f()))
    except Exception as e: print(type(e).__name__, e)
t(lambda: b"%s %b %d %05d %x %c %c %% %a %r" % (b"a\xff", bytearray(b"\x80"), 12, 7, 255, 200, b"z", "é", "q"))
t(lambda: b"mine %d\n" % 3); t(lambda: b"%s %s\r\n" % (b"GET", b"/")); t(lambda: bytearray(b"%s") % b"x")
t(lambda: b"%8s|%-8s|%.2s" % (b"\xe9b", b"\xe9b", b"\xe9bcd")); t(lambda: b"%(k)s %(n)d" % {b"k": b"v", b"n": 4}); t(lambda: b"%s" % B())
t(lambda: b"%f %.3g %e" % (1.5, 2.0, 1e10)); t(lambda: b"%s" % memoryview(b"view")); t(lambda: b"%s" % "str"); t(lambda: b"%s" % 5); t(lambda: b"%c" % 256); t(lambda: b"%c" % b"ab")
t(lambda: b"%d" % "x"); t(lambda: b"%s"); t(lambda: b"%s" % ()); t(lambda: b"x" % (1,)); t(lambda: b"%d %d" % (1,)); t(lambda: b"%(a)s" % {b"b": 1}); t(lambda: b"no" % {}); t(lambda: b"%*d" % (5, 3))
x = b"%d-"; x %= 5; y = "%d-"; y %= 5; print(x, y)
t(lambda: "%d %x %o %i" % (10**30, 10**30, 10**30, -10**20)); t(lambda: "%030d|%-30d|%+d" % (10**25, 10**25, 10**25)); t(lambda: "%s %r %a" % ("é", "é", "é")); t(lambda: "%c%c" % (233, "é"))
t(lambda: b"%d %x" % (10**30, 10**30)); t(lambda: "%.3d %5.3d" % (5, 5)); t(lambda: "%#x %#o %X" % (255, 8, 255)); t(lambda: "%d" % 3.99); t(lambda: "%5c|%-5c|" % ("a", 98)); t(lambda: "%5%|" % ()); t(lambda: "%*.*f" % (8, 2, 3.14159)); t(lambda: "%x" % 1.5); t(lambda: "%z" % 1); t(lambda: "%" % ())
t(lambda: "%(a)s %(b)5.1f" % {"a": 1, "b": 2.25}); t(lambda: "%s" % (1, 2)); t(lambda: "%s %s" % [1, 2]); t(lambda: "%-05d|%+05d|% d" % (3, 3, 3)); t(lambda: "%i" % True); t(lambda: "%s" % None); t(lambda: "%*d|" % (-5, 3))
print(NotImplemented, repr(...), [NotImplemented, ...])
t(lambda: "%s %d" % (1, "x")); t(lambda: "%s %x" % (1, 2.5)); t(lambda: b"%s %s" % (b"a", 3)); t(lambda: "%d" % ()); t(lambda: "%f" % "x"); t(lambda: "%s %f" % (1, "x")); t(lambda: "%c" % 1.5); t(lambda: "%c" % "ab"); t(lambda: "%(a" % {"a": 1}); t(lambda: "%(a)s" % 1); t(lambda: "%5" % 1); t(lambda: "%*d" % ("x", 1)); t(lambda: "x" % 5); t(lambda: "x" % [5])
B = 10**30
for s in ("", "d", "x", "X", "o", "b", "#x", "+d", " ,", "_x", "_b", "_o", "040d", ">35", "<35x", "^40,", "e", ".3f", "g", "n", "c", "#o"): t(lambda: (format(B, s), format(-B, s), format(255, s), format(2**47, s), format(-2**62, s)))
t(lambda: f"{'é'!a} {'é'!r:>6} {True:5} {True} {True:d} {True:x} {-255:#x} {255:_o}")
t(lambda: format(-1, "c")); t(lambda: format(0x110000, "c")); t(lambda: "%s" % [1]); t(lambda: "%d" % [1]); t(lambda: "%.*d" % (4, 7))
