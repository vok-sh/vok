// String search methods at UTF-16 surrogate pair midpoints and with lone surrogates.
const e = "\ud83d\ude00";
console.log(e.indexOf("", 0), e.indexOf("", 1), e.indexOf("", 1.9), e.indexOf("", 2), e.indexOf("", 9));
console.log(e.lastIndexOf("", 0), e.lastIndexOf("", 1), e.lastIndexOf("", 1.9), e.lastIndexOf("", 2), e.lastIndexOf("", 9));
console.log(e.lastIndexOf("\ud83d"), e.lastIndexOf("\ude00"), e.lastIndexOf("\ud83d", 0), e.lastIndexOf("\ude00", 0), e.lastIndexOf(e, 1));
console.log(e.startsWith("", 1), e.endsWith("", 1), e.startsWith("\ude00", 1), e.endsWith("\ud83d", 1));
const s = "a\ud83d\ude00b";
console.log(s.startsWith("b", 2), s.endsWith("a", 2), s.startsWith("\ude00b", 2), s.endsWith("a\ud83d", 2), s.startsWith("b", 3), s.endsWith("a", 1));
console.log(s.indexOf("", 2), s.lastIndexOf("", 2), s.includes("", 2), s.includes("\ude00", 2), s.includes("\ud83d", 2));
