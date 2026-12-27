# Package resources and metadata (heavy stdlib import tree, run outside --gc-stress).
import importlib.resources, importlib.metadata
print(importlib.resources.files("json").joinpath("decoder.py").is_file(), len(list(importlib.metadata.distributions(path=[]))))
