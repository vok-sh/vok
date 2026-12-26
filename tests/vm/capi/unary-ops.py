# Unary operators (__neg__, __pos__, __abs__, __invert__) on CPython C types and their Python subclasses.
import datetime
import decimal

td = datetime.timedelta(days=1, hours=2, minutes=-3)
print(repr(-td))
print(repr(+td))
print(repr(abs(-td)))
print(repr(td.__neg__()), repr(td.__pos__()), repr((-td).__abs__()))

d = decimal.Decimal("-12.50")
print(repr(-d), repr(+d), repr(abs(d)))
print(repr(decimal.Decimal("0.00").__neg__()))


class SubTD(datetime.timedelta):
    def __neg__(self):
        return super().__neg__() * 2


st = SubTD(hours=3)
print(repr(-st), repr(+st), repr(abs(-st)))
