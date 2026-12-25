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
