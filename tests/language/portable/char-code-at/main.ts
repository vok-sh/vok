// charCodeAt returns a number (NaN out of range) with JS ToIntegerOrInfinity index semantics on every host.
const ascii = "hi";
const bmp = "안";
const astral = "a😀b";
const empty = "";

console.log(ascii.charCodeAt(0), ascii.charCodeAt(1), ascii.charCodeAt(2), ascii.charCodeAt(-1));
console.log(ascii.charCodeAt(), empty.charCodeAt());
console.log(ascii.charCodeAt(NaN), empty.charCodeAt(NaN));
console.log(ascii.charCodeAt(-0.5), ascii.charCodeAt(-0.999999), ascii.charCodeAt(1.9));
console.log(ascii.charCodeAt(Infinity), ascii.charCodeAt(-Infinity), ascii.charCodeAt(2 ** 32), ascii.charCodeAt(2 ** 53));
console.log(bmp.charCodeAt(0), bmp.charCodeAt(1));
console.log(astral.charCodeAt(0), astral.charCodeAt(1), astral.charCodeAt(2), astral.charCodeAt(3), astral.charCodeAt(4));

const oob = ascii.charCodeAt(5);
console.log(Number.isNaN(oob), oob === -1, oob + 1, oob ? "yes" : "no", oob || 7);

// Bitwise operators, number inference, lambda return inference, optional chaining, and literal unions.
const c0 = ascii.charCodeAt(0);
console.log(c0 & 0x0f, c0 << 1);

let h = 0;
for (const c of "hello") {
    h = (h * 31 + c.charCodeAt(0)) | 0;
}
console.log(h);

let code = 0;
code = ascii.charCodeAt(9);
console.log(code, Number.isNaN(code));

let sum = 0;
for (let i = 0; i < ascii.length; i++) {
    sum += ascii.charCodeAt(i);
}
console.log(sum);

const words = ["a", "bc"];
const mapped = words.map((w) => w.charCodeAt(1));
console.log(mapped[0], mapped[1], Number.isNaN(mapped[0]));

function maybeText(on: boolean): string | undefined {
    return on ? "z" : undefined;
}
const maybeSome = maybeText(true);
const maybeNone = maybeText(false);
console.log(maybeSome?.charCodeAt(0), maybeSome?.charCodeAt(3), maybeNone?.charCodeAt(0));

type Key = "hi" | "ok";
const key: Key = "ok";
console.log(key.charCodeAt(0), key.charCodeAt(9));

const buf = new Uint8Array(2);
buf[0] = 1;
buf[1] = 5;
console.log(ascii.charCodeAt(buf[0]), ascii.charCodeAt(buf[1]));
