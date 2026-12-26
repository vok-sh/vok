// Binary tree traversal with yield* delegation, return values, and finally cleanup.
class Node {
  constructor(val, left = null, right = null) {
    this.val = val;
    this.left = left;
    this.right = right;
  }
}

const cleanup = [];

function* inorder(node, depth = 0) {
  if (!node) return 0;
  try {
    const leftCount = yield* inorder(node.left, depth + 1);
    yield `${depth}:${node.val}`;
    const rightCount = yield* inorder(node.right, depth + 1);
    return leftCount + 1 + rightCount;
  } finally {
    cleanup.push(node.val);
  }
}

function* wrapper(root) {
  const total = yield* inorder(root);
  yield `total=${total}`;
  return total;
}

const tree = new Node(
  4,
  new Node(2, new Node(1), new Node(3)),
  new Node(6, new Node(5), new Node(7))
);

const all = [];
const g = wrapper(tree);
let step = g.next();
while (!step.done) {
  all.push(step.value);
  step = g.next();
}
console.log("inorder:", all.join(", "));
console.log("returned:", step.value);
console.log("cleanup:", cleanup.join(","));

cleanup.length = 0;
const partial = [];
for (const item of inorder(tree)) {
  partial.push(item);
  if (partial.length === 3) break;
}
console.log("partial:", partial.join(", "));
console.log("partial cleanup:", cleanup.join(","));

function* innerReturn() {
  try {
    yield "a";
    yield "b";
  } finally {
    cleanup.push("inner-fin");
  }
  return "inner-done";
}

function* outerDelegate() {
  try {
    const r = yield* innerReturn();
    yield `got:${r}`;
  } finally {
    cleanup.push("outer-fin");
  }
}

cleanup.length = 0;
const g2 = outerDelegate();
console.log("g2.1:", g2.next().value);
console.log("g2.ret:", JSON.stringify(g2.return("early")));
console.log("g2.cleanup:", cleanup.join(","));
