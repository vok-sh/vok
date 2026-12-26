# compile() with ast.AST nodes, raw expressions inside JoinedStr, synthetic non-identifier and keyword names, and mode validation.
import ast

# 1. Plain Module and Expression AST compilation.
mod = ast.parse("def add(x, y): return x + y")
ns = {}
exec(compile(mod, "<ast>", "exec"), ns)
print("exec:", ns["add"](20, 22))
expr = ast.parse("6 * 7", mode="eval")
print("eval:", eval(compile(expr, "<expr>", "eval")))

# 2. Raw expression and non-str Constant inside JoinedStr, plus synthetic non-identifier & keyword names.
fn = ast.FunctionDef(
    name="<builder:'/hi'>",
    args=ast.arguments(
        posonlyargs=[],
        args=[ast.arg(".self", None), ast.arg("from", None)],
        vararg=None,
        kwonlyargs=[],
        kw_defaults=[],
        kwarg=ast.arg(".kwargs", None),
        defaults=[],
    ),
    body=[
        ast.Return(
            ast.JoinedStr(
                values=[
                    ast.Constant("/hello/"),
                    ast.Call(
                        func=ast.Attribute(value=ast.Name(".self", ast.Load()), attr="fmt", ctx=ast.Load()),
                        args=[ast.Name("from", ast.Load())],
                        keywords=[],
                    ),
                    ast.Constant(":"),
                    ast.Subscript(
                        value=ast.Name(".kwargs", ast.Load()),
                        slice=ast.Constant("tag"),
                        ctx=ast.Load(),
                    ),
                    ast.Constant(":a\nb"),
                ]
            )
        )
    ],
    decorator_list=[],
)
# Also a recursive synthetic function inside a top-level if block.
rec = ast.FunctionDef(
    name="<rec:fact>",
    args=ast.arguments(posonlyargs=[], args=[ast.arg("n", None)], vararg=None, kwonlyargs=[], kw_defaults=[], kwarg=None, defaults=[]),
    body=[
        ast.If(
            test=ast.Compare(left=ast.Name("n", ast.Load()), ops=[ast.LtE()], comparators=[ast.Constant(1)]),
            body=[ast.Return(ast.Constant(1))],
            orelse=[
                ast.Return(
                    ast.BinOp(
                        left=ast.Name("n", ast.Load()),
                        op=ast.Mult(),
                        right=ast.Call(
                            func=ast.Name("<rec:fact>", ast.Load()),
                            args=[ast.BinOp(left=ast.Name("n", ast.Load()), op=ast.Sub(), right=ast.Constant(1))],
                            keywords=[],
                        ),
                    )
                )
            ],
        )
    ],
    decorator_list=[],
)
m = ast.Module(body=[fn, ast.If(test=ast.Constant(True), body=[rec], orelse=[])], type_ignores=[])
ast.fix_missing_locations(m)
code = compile(m, "<werkzeug>", "exec")
# Caller's AST names remain untouched.
print("ast-kept:", fn.name, fn.args.args[0].arg, fn.args.args[1].arg, fn.args.kwarg.arg)
globs, locs = {}, {}
exec(code, globs, locs)
builder = locs["<builder:'/hi'>"]
class Obj:
    def fmt(self, x): return x.upper()
print("builder:", builder.__name__, repr(builder(Obj(), "vok", tag="ok")))
ns2 = {}
exec(code, ns2)
print("rec:", ns2["<rec:fact>"](5))

# 3. Mode mismatch and invalid source types raise TypeError.
try:
    compile(ast.parse("1 + 2", mode="eval"), "<bad-mode>", "exec")
except TypeError as e:
    print("bad-mode:", type(e).__name__)
try:
    compile(123, "<bad>", "exec")
except TypeError as e:
    print("bad-compile:", type(e).__name__)
