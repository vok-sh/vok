from typing import Annotated, Literal, Final, ClassVar, get_type_hints

class Service:
    version: ClassVar[str] = "1.0"
    limit: Final[int] = 100
    def handle(self, req: Annotated[str, "nonempty"], mode: Literal["r", "w"] = "r") -> int:
        return len(req)

print("svc:", sorted(get_type_hints(Service).items()))
print("object dict has ann:", "__annotations__" in object.__dict__)
print("handle:", sorted(get_type_hints(Service.handle).items()))
print("handle extras:", sorted(get_type_hints(Service.handle, include_extras=True).items()))
