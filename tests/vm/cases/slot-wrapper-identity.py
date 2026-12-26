# Built-in slot wrappers and __repr__ are distinct per class, and pprint handles nested dicts/lists/sets.
import pprint

print(list.__repr__ is dict.__repr__, int.__repr__ is float.__repr__, list.__repr__ == dict.__repr__, list.__repr__ is list.__repr__)
print({int.__add__: 1}.get(float.__add__), int.__add__ == float.__add__, int.__add__ is int.__add__)
pprint.pprint({"b": [1, 2, (3, 4)], "a": {"x": {1, 2}}, "long": ["abcdefghij" * 3, "klmnopqrst" * 3, "uvwxyz" * 4]})
