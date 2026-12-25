class Node1 { v: number; next: Node1 | undefined = undefined; constructor(v: number) { this.v = v; } }
class Secret { private seen = 2; static many = 3; readonly r = "x"; get double(): number { return this.seen * 2; } }
class Animal { name: string; constructor(name: string) { this.name = name; } }
type Shape = { kind: "circle"; r: number } | { kind: "square"; side: number };
const shapes: Shape[] = [{ kind: "circle", r: 1 }, { kind: "square", side: 2 }];
console.log(new Secret());
console.log(shapes, shapes[0]);
const n4 = new Node1(4); const n3 = new Node1(3); n3.next = n4; const n2 = new Node1(2); n2.next = n3; const n = new Node1(1); n.next = n2;
console.log(n);
const mixed: (string | number)[] = ["a", 1];
console.log(mixed, mixed[0], mixed[1]);
const tuple: [string, number] = ["a", 1];
console.log(tuple, [tuple]);
console.log(Object.keys({ a: 1 }));
