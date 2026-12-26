// structuredClone: primitives, nested structures, cycles, shared refs, sparse arrays.
const prims = [undefined, null, true, false, 0, -0, 42, 3.14, NaN, Infinity, -Infinity, "", "hello", 12345678901234567890n];
for (const p of prims) {
  const c = structuredClone(p);
  const same = Object.is(p, c);
  console.log("prim:", Object.is(p, -0) ? "-0" : String(p), "same:", same);
}

// Nested object + mutation isolation
const orig = {
  a: 1,
  nested: { list: [10, 20, { deep: "ok" }] },
};
const clone = structuredClone(orig);
clone.nested.list[2].deep = "changed";
console.log("isolated:", orig.nested.list[2].deep, clone.nested.list[2].deep);

// Cyclic object graph
const nodeA = { name: "A" };
const nodeB = { name: "B", next: nodeA };
nodeA.next = nodeB;
nodeA.self = nodeA;

const clonedA = structuredClone(nodeA);
console.log(
  "cycle:",
  clonedA !== nodeA,
  clonedA.self === clonedA,
  clonedA.next !== nodeB,
  clonedA.next.name,
  clonedA.next.next === clonedA
);

// Shared diamond reference preserves identity
const leaf = { id: 99 };
const diamond = { left: leaf, right: leaf };
const clonedDiamond = structuredClone(diamond);
console.log(
  "diamond:",
  clonedDiamond.left !== leaf,
  clonedDiamond.left === clonedDiamond.right,
  clonedDiamond.left.id
);

// Sparse array preserves holes
const sparse = new Array(5);
sparse[1] = "a";
sparse[3] = "b";
const clonedSparse = structuredClone(sparse);
console.log(
  "sparse:",
  clonedSparse.length,
  0 in clonedSparse,
  1 in clonedSparse,
  2 in clonedSparse,
  3 in clonedSparse,
  4 in clonedSparse
);

// Non-enumerable properties and getters are evaluated/dropped per spec
const fancy = { visible: 1 };
Object.defineProperty(fancy, "hidden", { value: 2, enumerable: false });
Object.defineProperty(fancy, "computed", {
  enumerable: true,
  get() { return 33; },
});
const clonedFancy = structuredClone(fancy);
console.log("fancy:", JSON.stringify(clonedFancy), "hidden" in clonedFancy);
