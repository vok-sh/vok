// A field written `T | null` is `null` when it is empty, one written `T | undefined` is undefined, and `n?: T` is left out.
type Row = { id: number; note: string | null; size: null | number; tag: string | undefined; more?: number };
const empty: Row = { id: 1, note: null, size: null, tag: undefined };
const full: Row = { id: 2, note: "it's", size: 2.5, tag: "x", more: 3 };
console.log(empty, full);
console.log([empty]);
class Link { name = "a"; next: Link | null = null; }
const link = new Link(); console.log(link);
link.next = new Link(); console.log(link);
type Leaf = { deep: string | null };
type Tree = { value: number; list: number[] | null; left: Leaf | null };
const tree: Tree = { value: 1, list: null, left: { deep: null } }; console.log(tree);
// An instance has each field of its class, also one that is undefined.
class Item { n: number; s?: number; next: string | null = null; constructor(n: number) { this.n = n; this.s = undefined; } }
const item = new Item(1);
console.log(item, item.s, [item]);
class Bare { a?: string; }
console.log(new Bare());
// A tuple is an array, however long.
const seven: [number, string, boolean, number, number, number, number] = [1, "a", true, 4, 5, 6, 7];
const eight: [number, number, number, number, number, number, number, number] = [1, 2, 3, 4, 5, 6, 7, 8];
console.log(seven); console.log(eight); const held = { eight }; console.log(held);
