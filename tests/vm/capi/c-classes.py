# Class methods and constants of classes from C, and of classes made from them.
import datetime, decimal, array, collections
class DT(datetime.datetime):
    def hi(self): return "hi"
def t(f):
    try: print(f())
    except Exception as e: print(type(e).__name__, e)
t(lambda: DT(2020, 1, 2)); t(lambda: DT(2020, 1, 2).hi()); t(lambda: DT(2020, 1, 2).year); t(lambda: type(DT.now()).__name__); t(lambda: DT.fromisoformat("2020-01-02")); t(lambda: DT(2020,1,2) + datetime.timedelta(1)); t(lambda: DT.max); t(lambda: isinstance(DT(2020,1,1), datetime.date)); t(lambda: DT(2020,1,2).isoformat()); t(lambda: datetime.datetime.now().__class__.__name__); t(lambda: DT.__mro__)
class DD(decimal.Decimal):
    pass
t(lambda: DD("1.5") + 1); t(lambda: type(DD.from_float(1.5)).__name__); t(lambda: DD("2").sqrt())
class TZ(datetime.tzinfo):
    def utcoffset(self, d): return datetime.timedelta(hours=1)
    def tzname(self, d): return "X"
    def dst(self, d): return None
t(lambda: datetime.datetime(2020,1,1,tzinfo=TZ()).isoformat()); t(lambda: datetime.datetime(2020,1,1,tzinfo=TZ()).strftime("%z %Z"))
print(datetime.date.today() >= datetime.date(2026, 1, 1), datetime.datetime.strptime("2026-12-26", "%Y-%m-%d"), datetime.datetime.fromtimestamp(0, datetime.timezone.utc), datetime.timedelta.max)
class E(datetime.date):
    @classmethod
    def today(cls): return super().today().replace(2020, 1, 1)
print(E.today(), type(E.today()).__name__)
