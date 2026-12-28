let closed = 0;
function makeSetLike(vals) {
  return {
    size: vals.length,
    has(v) { return vals.includes(v); },
    keys() {
      let i = 0;
      return {
        next() {
          if (i < vals.length) return { done: false, value: vals[i++] };
          return { done: true, value: undefined };
        },
        return() { closed++; return { done: true }; }
      };
    }
  };
}
const s = new Set([1, 2, 3]);
console.log([...s.union(makeSetLike([3, 4]))].join(","));
console.log([...s.intersection(makeSetLike([2, 4]))].join(","));
console.log([...s.difference(makeSetLike([2]))].join(","));
console.log([...s.symmetricDifference(makeSetLike([2, 4]))].join(","));
console.log(s.isSupersetOf(makeSetLike([1, 9, 2])), closed);
console.log(s.isDisjointFrom(makeSetLike([9, 2, 8])), closed);

// GetSetRecord: ToIntegerOrInfinity before < 0 check (-0.5 -> 0, 2.9 -> 2, -1 -> RangeError)
{
  const s2 = new Set([1, 2]);
  const negFrac = { size: -0.5, has: () => false, keys: () => [].values() };
  console.log("negFrac-superset:", s2.isSupersetOf(negFrac));
  console.log("negFrac-subset:", s2.isSubsetOf(negFrac));
  const posFrac = { size: 2.9, has: (v) => s2.has(v), keys: () => [1, 2].values() };
  console.log("posFrac-superset:", s2.isSupersetOf(posFrac));
  try {
    s2.isSupersetOf({ size: -1, has: () => false, keys: () => [].values() });
    console.log("negOne: no-throw");
  } catch (e) {
    console.log("negOne:", e.name);
  }
}

// Live `this` iteration during other.has() and other.keys()
{
  const s3 = new Set([1, 2, 3]);
  const o3 = {
    size: 5,
    has(v) { if (v === 1) { s3.delete(2); s3.add(4); } return v === 1 || v === 3 || v === 4; },
    keys() { return [].values(); }
  };
  console.log("inter-small-live:", [...s3.intersection(o3)].join(","));

  const s4 = new Set([1, 2, 3]);
  const o4 = {
    size: 2,
    has() { return true; },
    keys() { s4.delete(2); s4.add(4); return [1, 2, 3, 4].values(); }
  };
  console.log("inter-large-live:", [...s4.intersection(o4)].join(","));

  const s5 = new Set([1, 2, 3]);
  const o5 = {
    size: 1,
    has() { return false; },
    keys() { s5.delete(2); s5.add(4); return [1].values(); }
  };
  console.log("diff-large-copy:", [...s5.difference(o5)].join(","));

  const s6 = new Set([1, 2]);
  const o6 = {
    size: 5,
    has(v) { if (v === 1) s6.add(3); return v === 1 || v === 2; },
    keys() { return [].values(); }
  };
  console.log("subset-live:", s6.isSubsetOf(o6));

  const s7 = new Set([1, 2]);
  const o7 = {
    size: 5,
    has(v) { if (v === 1) s7.add(3); return v === 3; },
    keys() { return [].values(); }
  };
  console.log("disjoint-live:", s7.isDisjointFrom(o7));

  // Built-in Set with overridden own .size must respect other.size (ECMA-262 §24.2.4.13/14).
  const b0 = new Set([1, 2]);
  Object.defineProperty(b0, "size", { value: 0 });
  console.log("subset-own-size:", new Set([1, 2]).isSubsetOf(b0));
  const b99 = new Set([1, 2]);
  Object.defineProperty(b99, "size", { value: 99 });
  console.log("superset-own-size:", new Set([1, 2]).isSupersetOf(b99));

  // intersection must re-check `this` after other.has(k) returns true (ECMA-262 §24.2.4.9 step 6.b.iii.3).
  const sDel = new Set([1, 2]);
  const oDel = {
    size: 5,
    has(v) { if (v === 1) sDel.delete(1); return true; },
    keys() { return [].values(); }
  };
  console.log("inter-delete-current:", [...sDel.intersection(oDel)].join(","));
}
