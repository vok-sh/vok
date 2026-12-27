// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// The agent's code mode runner (@vok/ai/agent/code): runs one JavaScript function received over stdin in a process
// isolated from the machine (SpawnOptions.isolated on Linux, default-deny Seatbelt VOK_ISOLATE=readonly on macOS), on
// the VM's --sandbox-ipc realm (no JIT, no Node/FS/process/read/readline/import globals). Neither the runner nor the
// user body is stored on disk; the per-run frame nonce and JSON-quoted body arrive on stdin lines 1 and 2 via the
// private __readline capability passed solely to this bootstrap closure.
//   out: MARK {"kind": "call", "call": NAME, "input": JSON text}   in: {"ok": bool, "text": what the tool said}
//   out: MARK {"kind": "done", "done": bool, "value": the JSON of the function's value, or why it threw}
(() => {
  const rawLog = console.log.bind(console);
  const rawApply = Reflect.apply;
  const rawString = String;
  const rawCharCodeAt = String.prototype.charCodeAt;
  const rawReplaceAll = String.prototype.replaceAll;
  const rawJsonParse = JSON.parse;
  const HEX = "0123456789abcdef";

  function safeStr(v) {
    if (typeof v === "string") { return v; }
    try { return rawString(v); } catch { return ""; }
  }

  function jsonQuote(s) {
    let out = "\"";
    for (let i = 0; i < s.length; i++) {
      const c = rawApply(rawCharCodeAt, s, [i]);
      if (c === 34) { out += "\\\""; }
      else if (c === 92) { out += "\\\\"; }
      else if (c === 8) { out += "\\b"; }
      else if (c === 12) { out += "\\f"; }
      else if (c === 10) { out += "\\n"; }
      else if (c === 13) { out += "\\r"; }
      else if (c === 9) { out += "\\t"; }
      else if (c < 32) {
        out += "\\u00" + HEX[(c >> 4) & 15] + HEX[c & 15];
      } else {
        out += s[i];
      }
    }
    return out + "\"";
  }

  const nonce = __readline();
  if (nonce === null || nonce === "") { return; }
  const bodyLine = __readline();
  if (bodyLine === null) { return; }
  let body = "";
  try {
    const decoded = rawJsonParse(bodyLine);
    if (typeof decoded !== "string") { return; }
    body = decoded;
  } catch { return; }
  const MARK = "\u001e" + nonce + ":";

  const clean = (v) => typeof v === "string" ? rawApply(rawReplaceAll, v, ["\u001e", ""]) : v;
  const methods = ["log", "info", "warn", "debug", "error", "dir", "table", "trace"];
  for (let m = 0; m < methods.length; m++) {
    const name = methods[m];
    if (typeof console[name] === "function") {
      const orig = console[name].bind(console);
      console[name] = function() {
        const cleaned = [];
        for (let i = 0; i < arguments.length; i++) { cleaned[i] = clean(arguments[i]); }
        return rawApply(orig, console, cleaned);
      };
    }
  }

  function say(ok, value) {
    const valStr = safeStr(value);
    rawLog(MARK + "{\"kind\":\"done\",\"done\":" + (ok === true ? "true" : "false") + ",\"value\":" + jsonQuote(valStr) + "}");
  }

  // One answer line, read a byte at a time so nothing past it is taken; a closed pipe (the console stopped the run) ends
  // the program.
  function call(name, input) {
    const nameStr = safeStr(name);
    const inputStr = safeStr(input);
    rawLog(MARK + "{\"kind\":\"call\",\"call\":" + jsonQuote(nameStr) + ",\"input\":" + jsonQuote(inputStr) + "}");
    const line = __readline();
    if (line === null) { throw new Error("code runner stdin closed"); }
    return line;
  }

  let code = null;
  try {
    code = new Function("__call", "__done", body);
  } catch (error) {
    say(false, safeStr(error));
  }
  if (code !== null) {
    code(call, (value, ok) => say(ok === true, value === undefined ? "null" : safeStr(value)));
  }
})();
