let calls = 0;
function makeRec(): { x: number; y: number } {
    calls += 1;
    return { x: 10, y: 20.5 };
}

function run(): void {
    console.log(Object.is(NaN, NaN), Object.is(NaN, 1.0));
    console.log(Object.is(0.0, -0.0), Object.is(-0.0, -0.0), Object.is(0.0, 0.0));
    console.log(Object.is(1, 1), Object.is(1, 2), Object.is("a", "a"), Object.is("a", "b"));
    console.log(Object.is(undefined, undefined), Object.is(null, undefined));

    const maybeNaN: number | undefined = NaN;
    const maybeZero: number | undefined = -0.0;
    const maybeNone: number | undefined = undefined;
    console.log(Object.is(maybeNaN, NaN), Object.is(maybeZero, 0.0), Object.is(maybeNone, undefined));

    const rec = { a: 1, b: 2, c: 3 };
    console.log(Object.keys(rec).join(","));
    console.log(Object.values(rec).join(","));
    console.log(Object.entries(rec).map(([k, v]) => `${k}=${v}`).join(","));

    console.log(Object.values(makeRec()).join(","), calls);

    const fromRec = Object.fromEntries(Object.entries(rec));
    console.log(Object.entries(fromRec).map(([k, v]) => `${k}:${v}`).join(","));

    const pairs: [string, number][] = [["k1", 7], ["k2", 8]];
    const dict = Object.fromEntries(pairs);
    console.log(Object.keys(dict).join(","), Object.values(dict).join(","));

    const mergedRec = Object.assign({}, rec, { b: 20, c: 30 });
    console.log(mergedRec.a, mergedRec.b, mergedRec.c);

    let target: Record<string, number> = { a: 1, b: 2 };
    const ret = Object.assign(target, { b: 20, c: 30 });
    console.log(Object.entries(target).map(([k, v]) => `${k}=${v}`).join(","));
    console.log(Object.entries(ret).map(([k, v]) => `${k}=${v}`).join(","));
}

run();
