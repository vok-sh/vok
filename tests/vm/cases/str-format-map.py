class DefaultMap(dict):
    def __missing__(self, key):
        return f"<{key}>"

class CustomMapping:
    def __getitem__(self, key):
        return f"val:{key}"

class Box:
    def __init__(self, name):
        self.name = name

m = DefaultMap(a="ok", x=42, w=">5", box=Box("vok"))
print("{a} {missing} {box.name} |{x:{w}}|".format_map(m))
print("{alpha} {0a}".format_map(CustomMapping()))
print("{a[0a]}".format_map({"a": {"0a": "sub"}}))
for fn in [
    lambda: "{0a}".format(1),
    lambda: "{a}".format_map(mapping=m),
    lambda: "{a}".format_map(m, extra=1),
]:
    try:
        fn()
    except Exception as e:
        print(type(e).__name__, e)
for bad_fmt, arg in [("{}", m), ("{0}", m), ("{a}", 123)]:
    try:
        bad_fmt.format_map(arg)
    except Exception as e:
        print(type(e).__name__, e)
