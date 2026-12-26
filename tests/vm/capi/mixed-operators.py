# Operators between C objects and Python ones, import errors, package metadata, and ast's fields.
import ast
t = compile("if x or y:\n    from ._core._a import b as c, d\n    from . import e\n    from ..z import q\n", "f", "exec", ast.PyCF_ONLY_AST)
for s in t.body[0].body: print(s.module, s.level, [(a.name, a.asname) for a in s.names], s.module is None)
import io, datetime
class Eq:
    def __init__(self, w): self.w = w
    def __eq__(self, o): return self.w == getattr(o, "w", o)
class Add:
    def __radd__(self, o): return ("radd", o)
    def __rsub__(self, o): return NotImplemented
print(Eq(io.StringIO()) == 3, io.StringIO() == Eq(3), datetime.date(2026, 1, 1) + Add(), datetime.date(2026, 1, 2) - datetime.date(2026, 1, 1))
try: datetime.date(2026, 1, 1) - Add()
except TypeError as e: print("TypeError")
print(3 * datetime.timedelta(1), datetime.timedelta(1) * 3, datetime.timedelta(1) == 3, datetime.date(2026, 1, 1).__add__(3))
print(ImportError("x").name, ImportError("x", name="n", path="p").name, ImportError("x").msg)
try: import nonesuch
except ImportError as e: print(e.name, e.path, e.msg)
import importlib.resources, importlib.metadata
print(importlib.resources.files("json").joinpath("decoder.py").is_file(), len(list(importlib.metadata.distributions(path=[]))))
