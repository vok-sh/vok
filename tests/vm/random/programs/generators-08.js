// Generator methods on classes/objects, recursive graph DFS, and prototype metadata.
class Graph {
  #adj = new Map();

  addEdge(from, to) {
    if (!this.#adj.has(from)) this.#adj.set(from, []);
    this.#adj.get(from).push(to);
    return this;
  }

  *dfs(start, visited = new Set()) {
    if (visited.has(start)) return;
    visited.add(start);
    yield start;
    const neighbors = this.#adj.get(start) || [];
    for (const n of neighbors) {
      yield* this.dfs(n, visited);
    }
  }

  *edges() {
    for (const [u, list] of this.#adj.entries()) {
      for (const v of list) yield `${u}->${v}`;
    }
  }

  static *chain(...iterables) {
    for (const it of iterables) yield* it;
  }
}

const g = new Graph();
g.addEdge("A", "B")
  .addEdge("A", "C")
  .addEdge("B", "D")
  .addEdge("C", "D")
  .addEdge("D", "E")
  .addEdge("E", "A");

console.log("dfs:", [...g.dfs("A")].join(","));
console.log("edges:", [...g.edges()].join(" "));
console.log("chained:", [...Graph.chain([1, 2], g.dfs("C"), "xy")].join(","));

const obj = {
  prefix: "item",
  *gen(n) {
    for (let i = 0; i < n; i++) yield `${this.prefix}#${i}`;
  },
};

console.log("obj gen:", [...obj.gen(3)].join(","));

function* sample() {
  yield 1;
}
const inst = sample();
console.log("tags:", Object.prototype.toString.call(sample), Object.prototype.toString.call(inst));
console.log("is Iterator:", inst instanceof Iterator);
console.log("proto chain:", Object.getPrototypeOf(Object.getPrototypeOf(Object.getPrototypeOf(inst))) === Iterator.prototype);
console.log("name/len:", sample.name, sample.length);
