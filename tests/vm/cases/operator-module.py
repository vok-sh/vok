# operator functions come from _operator as built-in natives, so storing one on a class does not bind self.
import operator


class Helper:
    join = operator.add
    pick = operator.getitem
    same = operator.eq


h = Helper()
print(h.join("a/", "b"), h.pick([10, 20, 30], 1), h.same(3, 3), h.same(3, 4))
print(operator.add(2, 3), operator.sub(7, 2), operator.mul(3, 4), operator.floordiv(7, 2), operator.mod(7, 4), operator.pow(2, 5))
print(operator.lt(1, 2), operator.le(2, 2), operator.gt(3, 2), operator.ge(2, 3), operator.ne(1, 2))
print(operator.neg(5), operator.pos(-5), operator.abs(-5), operator.inv(0), operator.truth([1]), operator.not_([]))
print(operator.is_(None, None), operator.is_not(1, 2), operator.contains([1, 2, 3], 2))
d = {"a": 1}
operator.setitem(d, "b", 2)
operator.delitem(d, "a")
print(d)
