# _frozen_importlib and _frozen_importlib_external are importlib's bootstrap modules, set up, in either import order.
import _frozen_importlib_external as external
import importlib
import importlib._bootstrap_external
import _frozen_importlib as bootstrap

print(external is importlib._bootstrap_external, bootstrap is importlib._bootstrap)
import sys
is_win = sys.platform == "win32"
print(("nt" in sys.builtin_module_names) == is_win)
print(("posix" in sys.builtin_module_names) == (not is_win))
print(("_winapi" in sys.builtin_module_names) == is_win)
print(importlib.import_module("json").dumps([1]))
