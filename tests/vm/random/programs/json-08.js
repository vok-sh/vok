// JSON Patch (RFC 6902) diff/apply engine using structuredClone and JSON.
function getParent(doc, pointer) {
  const parts = pointer.split("/").slice(1).map((p) => p.replace(/~1/g, "/").replace(/~0/g, "~"));
  let cur = doc;
  for (let i = 0; i < parts.length - 1; i++) {
    cur = cur[parts[i]];
  }
  return [cur, parts[parts.length - 1]];
}

function applyPatch(input, ops) {
  const doc = structuredClone(input);
  for (const op of ops) {
    const [parent, key] = getParent(doc, op.path);
    if (op.op === "add") {
      if (Array.isArray(parent)) {
        if (key === "-") parent.push(structuredClone(op.value));
        else parent.splice(Number(key), 0, structuredClone(op.value));
      } else {
        parent[key] = structuredClone(op.value);
      }
    } else if (op.op === "remove") {
      if (Array.isArray(parent)) parent.splice(Number(key), 1);
      else delete parent[key];
    } else if (op.op === "replace") {
      parent[key] = structuredClone(op.value);
    } else if (op.op === "move") {
      const [fromP, fromK] = getParent(doc, op.from);
      const val = Array.isArray(fromP) ? fromP.splice(Number(fromK), 1)[0] : fromP[fromK];
      if (!Array.isArray(fromP)) delete fromP[fromK];
      if (Array.isArray(parent)) parent.splice(Number(key), 0, val);
      else parent[key] = val;
    } else if (op.op === "copy") {
      const [fromP, fromK] = getParent(doc, op.from);
      parent[key] = structuredClone(fromP[fromK]);
    } else if (op.op === "test") {
      if (JSON.stringify(parent[key]) !== JSON.stringify(op.value)) {
        throw new Error("test failed at " + op.path);
      }
    }
  }
  return doc;
}

const initial = {
  title: "Draft",
  meta: { version: 1, author: "alice" },
  items: ["a", "b", "c"],
  "a/b": { "c~d": 10 },
};

const patch = [
  { op: "test", path: "/meta/version", value: 1 },
  { op: "replace", path: "/title", value: "Final" },
  { op: "replace", path: "/meta/version", value: 2 },
  { op: "add", path: "/items/1", value: "x" },
  { op: "add", path: "/items/-", value: "z" },
  { op: "remove", path: "/items/2" },
  { op: "copy", path: "/meta/reviewer", from: "/meta/author" },
  { op: "move", path: "/renamed", from: "/a~1b/c~0d" },
];

const updated = applyPatch(initial, patch);
console.log("orig:", JSON.stringify(initial));
console.log("updated:", JSON.stringify(updated));

try {
  applyPatch(updated, [{ op: "test", path: "/meta/version", value: 99 }]);
} catch (e) {
  console.log("test-fail:", e.message);
}
