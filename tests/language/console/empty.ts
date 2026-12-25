// The empty value of a field, a parameter or a variable that is itself written `T | null` is null as text and in console.log, and one
// written `T | undefined` is undefined.
type User = { email: string | null; age: number | null; nick: string | undefined; boss: Boss | null };
type Boss = { email: string | null; age: number };
const user: User = { email: null, age: null, nick: undefined, boss: null };
console.log(user.email, user.age, user.nick, user.boss);
console.log(`${user.email} ${user.age} ${user.nick}`, String(user.email));
user.email = "a@b.c"; user.age = 3; user.boss = { email: null, age: 1 };
console.log(user.email, `${user.age}`, user.boss);
function told(name: string | null, size: number | undefined, first: null | number): void { console.log(name, size, first, `<${name}>`); }
told(null, undefined, null); told("n", 1, 2);
let held: string | null = null; console.log(held); held = "text"; console.log(held);
class Node2 { next: Node2 | null = null; name = "n"; }
const node = new Node2(); console.log(node.next); node.next = new Node2(); console.log(node.next);
// The empty result of a function written so, too, evaluated once.
let calls = 0;
function find(at: number): string | null { calls += 1; return at > 0 ? "y" : null; }
function row(at: number): { id: number } | null { return at > 0 ? { id: at } : null; }
function boss(at: number): Node2 | null { return at > 0 ? node : null; }
function maybe(at: number): string | undefined { return at > 0 ? "m" : undefined; }
class Shelf { size = 1; first(at: number): number | null { return at > 0 ? this.size : null; } }
const shelf = new Shelf();
console.log(find(0), find(1), `${find(0)}`, String(find(1)), calls);
console.log(row(0), row(2)); console.log(boss(0)); console.log(maybe(0), maybe(1)); console.log(shelf.first(0), shelf.first(1));
