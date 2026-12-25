// console.log of an object or an array written in the call: nothing expects a type of it, so it has the record of its fields, as a `const` has.
class P { x: number = 1; }
function main(): void {
    const id = 7; const names = ["a", "b"]; const base = { a: 1, b: 2 };
    console.log({ a: 1 });
    console.log("user", { id: 1 });
    console.log({ id, names });
    console.log({ a: { b: [1, 2] }, s: "x", ok: true });
    console.log({ a: 1.5, t: `n${id}` }, { b: "two" });
    console.log({ p: new P(), m: new Map<string, number>([["k", 1]]) });
    console.log({ ...base, a: 3 });
    console.log([]);
    console.log("e", [], {});
}
main();
