// An object written in JSON.stringify: an empty value that is written `T | null` is null, and `x?: T` is left out.
type User = { name: string; email: string | null; age?: number; };
class Box { label: string | null = null; text(): string { return JSON.stringify({ label: this.label }); } }

function shown(id: number, note: string | null, more?: string): string { return JSON.stringify({ id, note, more }); }

function main(): void {
    const user: User = { name: "ann", email: null }; const full: User = { name: "bob", email: "b@x", age: 3 };
    console.log(JSON.stringify({ name: user.name, email: user.email, age: user.age }));
    console.log(JSON.stringify({ name: full.name, email: full.email, age: full.age }));
    console.log(JSON.stringify({ email: user.email ?? null }));
    console.log(shown(1, null), shown(2, "n", "m"), new Box().text());
    console.log(JSON.stringify({ users: [{ email: user.email }, { email: full.email }] }));
    console.log(JSON.stringify([{ email: user.email }]), JSON.stringify({ email: user.email }, null, 2));
    if (full.email !== null) { console.log(JSON.stringify({ email: full.email })); }
    // The value itself is as it was.
    const made = { email: user.email }; console.log(made.email ?? "none");
}
main();
