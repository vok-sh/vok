// Numbers to text and back where the last digit, the sign or the length is easy to lose.
const values = [0, -0, 1e-6, 1e-7, 1e-10, 0.001, 1000, 999.9999, 1.005, 1.45, 1.255, -2.5, -1e-9, -4.8345215176232156e-30, 1e21, 1e23,
    35117765632458030000, 5e-324, 1.7976931348623157e308, NaN, Infinity, -Infinity];
for (const x of values) {
    console.log(String(x), [0, 1, 2, 5, 20].map((d) => x.toFixed(d)).join(" "));
    console.log([1, 2, 3, 10, 17, 21].map((d) => x.toPrecision(d)).join(" "));
    console.log([0, 1, 5, 16, 20].map((d) => x.toExponential(d)).join(" "), x.toExponential());
}
const texts = ["123456789012345", "1234567890123456", "12345678901234567890", "123456789012345678901234567890", "0.12345678901234567890123",
    "-99999999999999999999.5px", "000000000000000000000000000012", "0.000000000000000000000000000012", "1".repeat(400), "12.5.6", "-0"];
for (const t of texts) { console.log(parseFloat(t), Number(t), parseInt(t)); }
// Deep nesting that is no circle.
for (const n of [10, 201, 500]) { console.log(JSON.stringify(JSON.parse("[".repeat(n) + "]".repeat(n))).length); }
