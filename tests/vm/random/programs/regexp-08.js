// Real-world URL/CSV/INI parser using RegExp features.
function parseIni(src) {
  const result = {};
  let section = "default";
  result[section] = {};
  const lines = src.split(/\r?\n/);
  const secRe = /^\s*\[(?<name>[^\]\s]+)\]\s*(?:[#;].*)?$/;
  const kvRe = /^\s*(?<key>[A-Za-z0-9_.-]+)\s*=\s*(?<val>.*?)\s*(?:[#;].*)?$/;

  for (const line of lines) {
    if (/^\s*(?:[#;].*)?$/.test(line)) continue;
    const sm = secRe.exec(line);
    if (sm) {
      section = sm.groups.name;
      if (!result[section]) result[section] = {};
      continue;
    }
    const km = kvRe.exec(line);
    if (km) {
      let v = km.groups.val;
      if (/^".*"$/.test(v)) {
        v = v.slice(1, -1).replace(/\\([nrt"\\])/g, (_, c) => {
          const map = { n: "\n", r: "\r", t: "\t", '"': '"', "\\": "\\" };
          return map[c];
        });
      }
      result[section][km.groups.key] = v;
    }
  }
  return result;
}

const ini = `
# global comment
mode = production

[server]
host = 127.0.0.1 ; loopback
port = 8080
banner = "hello\\tworld"

[cache]
enabled = true
max_items = 500
`;

const parsed = parseIni(ini);
for (const [sec, kvs] of Object.entries(parsed)) {
  const pairs = Object.entries(kvs).map(([k, v]) => `${k}=${JSON.stringify(v)}`).join(", ");
  console.log(`[${sec}] ${pairs}`);
}

// Simple CSV line parser handling quoted commas and escaped quotes
function parseCsvLine(line) {
  const fields = [];
  const re = /(?:^|,)(?:"((?:""|[^"])*)"|([^,]*))/g;
  let m;
  while ((m = re.exec(line)) !== null) {
    if (m[1] !== undefined) {
      fields.push(m[1].replace(/""/g, '"'));
    } else {
      fields.push(m[2]);
    }
    if (m.index === re.lastIndex) re.lastIndex++;
  }
  return fields;
}

console.log("csv1:", JSON.stringify(parseCsvLine('a,"b,c","d""e",f')));
console.log("csv2:", JSON.stringify(parseCsvLine('1,2,,4')));
