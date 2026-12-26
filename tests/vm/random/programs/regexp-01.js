// RegExp named capture groups, backreferences, and replace templates.
const logLines = [
  "2026-03-14 09:15:42 [INFO] auth user=alice latency=12ms",
  "2026-03-14 09:16:05 [WARN] db user=bob latency=245ms",
  "2026-03-14 09:17:19 [ERROR] api user=carol latency=1024ms",
  "malformed line without timestamp",
];

const lineRe = /^(?<date>\d{4}-\d{2}-\d{2}) (?<time>\d{2}:\d{2}:\d{2}) \[(?<level>[A-Z]+)\] (?<svc>\w+) user=(?<user>\w+) latency=(?<ms>\d+)ms$/;

for (const line of logLines) {
  const m = lineRe.exec(line);
  if (!m) {
    console.log("skip:", line);
    continue;
  }
  const g = m.groups;
  console.log(`${g.date} ${g.level} ${g.svc}/${g.user}=${g.ms}`);
}

// Named backreferences \k<name>
const dupWordRe = /\b(?<word>[a-z]+)\s+\k<word>\b/gi;
const text = "the the quick brown fox jumped jumped over the lazy lazy dog";
const dups = [];
for (const m of text.matchAll(dupWordRe)) {
  dups.push(m.groups.word + "@" + m.index);
}
console.log("dups:", dups.join(","));

// Replace with $<name> templates and callback receiving groups
const swapped = "2026-12-25 and 2027-01-01".replace(
  /(?<y>\d{4})-(?<m>\d{2})-(?<d>\d{2})/g,
  "$<d>/$<m>/$<y>"
);
console.log("swapped:", swapped);

const formatted = "item:apple=3, item:pear=12".replace(
  /item:(?<name>\w+)=(?<qty>\d+)/g,
  (match, p1, p2, offset, str, groups) => {
    return `${groups.name.toUpperCase()}[${Number(groups.qty) * 2}]`;
  }
);
console.log("formatted:", formatted);

// Duplicate named groups in alternative branches (ES2025) or optional named groups
const optRe = /(?<a>foo)|(?<b>bar)/;
const m1 = optRe.exec("bar");
console.log("opt:", m1.groups.a, m1.groups.b, Object.keys(m1.groups).join(","));

// HTML-like tag matching with \k<name>
const html = "<b>bold</b> <i>italic</i> <b>mismatch</i> <em>ok</em>";
const simpleTag = /<(?<t>[a-z]+)>(?<c>[^<]*)<\/\k<t>>/g;
const matchedTags = [];
for (const m of html.matchAll(simpleTag)) {
  matchedTags.push(m.groups.t + ":" + m.groups.c);
}
console.log("tags:", matchedTags.join(","));

// Named groups with replaceAll and split
const kv = "a=1;b=22;c=333";
const kvReplaced = kv.replaceAll(/(?<k>[a-z])=(?<v>\d+)/g, "$<v>:$<k>");
console.log("replaceAll:", kvReplaced);

const splitParts = "one:1,two:2,three:3".split(/(?<sep>[:,])/);
console.log("split-named:", splitParts.join("|"));
