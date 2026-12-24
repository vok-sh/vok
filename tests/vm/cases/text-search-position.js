// The position argument of a string's search: before the start is 0, past the end is the end, never counted from the end.
const s = "abcabc";
for (const at of [-100, -6, -1, 0, 1, 3, 6, 100, 1.9, -0.5, NaN, undefined, null, "2", Infinity, -Infinity]) {
    console.log(String(at), s.indexOf("a", at), s.indexOf("", at), s.includes("abc", at), s.startsWith("a", at),
        s.startsWith("abc", at), s.endsWith("c", at), s.endsWith("abc", at), s.lastIndexOf("a", at), "é한x".indexOf("x", at));
}
