// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// Stdio MCP server for the Vok VS Code extension. Exposes `check`, `test`, and `explain` over JSON-RPC 2.0 by
// invoking the configured `vok` toolchain directly with no shell interpolation.
import { spawn } from "child_process";
import * as fs from "fs";
import * as path from "path";
import * as readline from "readline";

const SUPPORTED_PROTOCOLS = ["2025-03-26", "2024-11-05"];
const DEFAULT_PROTOCOL = SUPPORTED_PROTOCOLS[0];
const MAX_OUTPUT_BYTES = 2 * 1024 * 1024;
const COMMAND_TIMEOUT_MS = 120_000;
const KILL_GRACE_MS = 2_000;

interface JsonRpcRequest {
  jsonrpc?: unknown;
  id?: unknown;
  method?: unknown;
  params?: unknown;
}

interface CommandResult {
  code: number | null;
  stdout: string;
  stderr: string;
  spawnError: string;
  timedOut: boolean;
  truncated: boolean;
}

interface ToolResult {
  content: Array<{ type: "text"; text: string }>;
  isError?: boolean;
}

const TOOLS = [
  {
    name: "check",
    description: "Type-check a Vok or VHTML file and return structured compiler diagnostics without running tests.",
    inputSchema: {
      type: "object",
      properties: {
        file: { type: "string", description: "Path to a .vok, .vhtml, or package.json file." },
        fix: { type: "boolean", description: "Apply verified compiler fixes when all diagnostics have safe edits." },
        denyWarnings: { type: "boolean", description: "Fail when any compiler warning is reported." },
      },
      required: ["file"],
      additionalProperties: false,
    },
  },
  {
    name: "test",
    description: "Run Vok tests for a file or folder and return structured JSON test results.",
    inputSchema: {
      type: "object",
      properties: {
        file: { type: "string", description: "Path to a .test.vok file or test directory." },
      },
      required: ["file"],
      additionalProperties: false,
    },
  },
  {
    name: "explain",
    description: "Explain compiler diagnostics, declarations, effects, and symbol context/docs for a Vok file.",
    inputSchema: {
      type: "object",
      properties: {
        file: { type: "string", description: "Path to a .vok or .vhtml file." },
        symbol: {
          type: "string",
          description: "Optional declaration name, module path, or space-separated words to explain.",
        },
      },
      required: ["file"],
      additionalProperties: false,
    },
  },
];

function vokBin(): string {
  const configured = (process.env.VOK_BIN ?? "").trim();
  return configured !== "" ? configured : "vok";
}

function serverVersion(): string {
  const configured = (process.env.VOK_MCP_VERSION ?? "").trim();
  return configured !== "" ? configured : "0.6.0";
}

function validateFileArg(raw: unknown): { ok: true; value: string } | { ok: false; error: string } {
  if (typeof raw !== "string") return { ok: false, error: "file must be a non-empty string path" };
  if (raw.trim() === "" || raw.includes("\0")) return { ok: false, error: "file must be a valid non-empty path" };
  if (raw.startsWith("-")) return { ok: false, error: "file path must not start with '-'" };
  return { ok: true, value: raw };
}

function rejectUnknownKeys(args: Record<string, unknown>, allowed: string[]): string | undefined {
  for (const key of Object.keys(args)) {
    if (!allowed.includes(key)) return `unknown argument: ${key}`;
  }
  return undefined;
}

function runVok(args: string[], cwd?: string): Promise<CommandResult> {
  return new Promise((resolve) => {
    const outChunks: Buffer[] = [];
    const errChunks: Buffer[] = [];
    let outBytes = 0;
    let errBytes = 0;
    let truncated = false;
    let settled = false;
    let timedOut = false;
    let killTimer: ReturnType<typeof setTimeout> | undefined;

    const child = spawn(vokBin(), args, {
      cwd: cwd && cwd !== "" ? cwd : undefined,
      stdio: ["ignore", "pipe", "pipe"],
    });

    const finish = (code: number | null, spawnError: string) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (killTimer) clearTimeout(killTimer);
      resolve({
        code,
        stdout: Buffer.concat(outChunks).toString("utf8"),
        stderr: Buffer.concat(errChunks).toString("utf8"),
        spawnError,
        timedOut,
        truncated,
      });
    };

    const timer = setTimeout(() => {
      timedOut = true;
      child.kill("SIGTERM");
      killTimer = setTimeout(() => {
        child.kill("SIGKILL");
        finish(null, "");
      }, KILL_GRACE_MS);
    }, COMMAND_TIMEOUT_MS);

    child.stdout.on("data", (chunk: Buffer) => {
      if (outBytes >= MAX_OUTPUT_BYTES) {
        truncated = true;
        return;
      }
      const room = MAX_OUTPUT_BYTES - outBytes;
      if (chunk.length > room) {
        outChunks.push(chunk.subarray(0, room));
        outBytes += room;
        truncated = true;
      } else {
        outChunks.push(chunk);
        outBytes += chunk.length;
      }
    });

    child.stderr.on("data", (chunk: Buffer) => {
      if (errBytes >= MAX_OUTPUT_BYTES) {
        truncated = true;
        return;
      }
      const room = MAX_OUTPUT_BYTES - errBytes;
      if (chunk.length > room) {
        errChunks.push(chunk.subarray(0, room));
        errBytes += room;
        truncated = true;
      } else {
        errChunks.push(chunk);
        errBytes += chunk.length;
      }
    });

    child.on("error", (err) => {
      finish(null, err.message);
    });

    child.on("close", (code) => {
      finish(code, "");
    });
  });
}

function workingDirFor(file: string): string | undefined {
  if (path.isAbsolute(file)) {
    try {
      return fs.statSync(file).isDirectory() ? file : path.dirname(file);
    } catch {
      return path.dirname(file);
    }
  }
  const fallback = (process.env.VOK_MCP_CWD ?? "").trim();
  return fallback !== "" ? fallback : undefined;
}

function failureResult(message: string): ToolResult {
  return { content: [{ type: "text", text: message }], isError: true };
}

function checkCommandFailure(res: CommandResult, label: string): ToolResult | undefined {
  if (res.spawnError !== "") return failureResult(`Failed to run ${vokBin()} ${label}: ${res.spawnError}`);
  if (res.timedOut) return failureResult(`Timed out running ${vokBin()} ${label} after ${COMMAND_TIMEOUT_MS} ms`);
  if (res.truncated) return failureResult(`Output of ${vokBin()} ${label} exceeded ${MAX_OUTPUT_BYTES} bytes`);
  return undefined;
}

async function handleCheck(args: Record<string, unknown>): Promise<ToolResult> {
  const unknown = rejectUnknownKeys(args, ["file", "fix", "denyWarnings"]);
  if (unknown) return failureResult(unknown);
  const checked = validateFileArg(args.file);
  if (!checked.ok) return failureResult(checked.error);
  if (args.fix !== undefined && typeof args.fix !== "boolean") return failureResult("fix must be a boolean");
  if (args.denyWarnings !== undefined && typeof args.denyWarnings !== "boolean") {
    return failureResult("denyWarnings must be a boolean");
  }

  const cmd = ["check", "--json"];
  if (args.fix === true) cmd.push("--fix");
  if (args.denyWarnings === true) cmd.push("--deny-warnings");
  cmd.push(checked.value);
  const res = await runVok(cmd, workingDirFor(checked.value));
  const failed = checkCommandFailure(res, "check");
  if (failed) return failed;
  const out = res.stdout.trim();
  if (out !== "") {
    try {
      JSON.parse(out);
      return { content: [{ type: "text", text: out }], isError: false };
    } catch {
      return failureResult(res.stderr.trim() || out);
    }
  }
  if (res.code !== 0) return failureResult(res.stderr.trim() || `vok check exited with code ${res.code}`);
  return { content: [{ type: "text", text: JSON.stringify({ ok: true, errors: [], warnings: [] }) }], isError: false };
}

async function handleTest(args: Record<string, unknown>): Promise<ToolResult> {
  const unknown = rejectUnknownKeys(args, ["file"]);
  if (unknown) return failureResult(unknown);
  const checked = validateFileArg(args.file);
  if (!checked.ok) return failureResult(checked.error);
  const res = await runVok(["test", "--json", checked.value], workingDirFor(checked.value));
  const failed = checkCommandFailure(res, "test");
  if (failed) return failed;
  const lines = res.stdout
    .split(/\r?\n/)
    .map((line) => line.trim())
    .filter((line) => line !== "");
  const parsed: unknown[] = [];
  for (const line of lines) {
    try {
      parsed.push(JSON.parse(line));
    } catch {
      // Keep non-JSON progress lines out of the parsed array; raw output is preserved when nothing parses.
    }
  }
  const payload =
    parsed.length > 0
      ? JSON.stringify({ ok: res.code === 0, exitCode: res.code, results: parsed, stderr: res.stderr.trim() })
      : JSON.stringify({ ok: res.code === 0, exitCode: res.code, stdout: res.stdout.trim(), stderr: res.stderr.trim() });
  return { content: [{ type: "text", text: payload }], isError: false };
}

async function handleExplain(args: Record<string, unknown>): Promise<ToolResult> {
  const unknown = rejectUnknownKeys(args, ["file", "symbol"]);
  if (unknown) return failureResult(unknown);
  const checked = validateFileArg(args.file);
  if (!checked.ok) return failureResult(checked.error);
  if (args.symbol !== undefined && typeof args.symbol !== "string") return failureResult("symbol must be a string");
  const cwd = workingDirFor(checked.value);

  const checkRes = await runVok(["check", "--types", checked.value], cwd);
  const failed = checkCommandFailure(checkRes, "check --types");
  if (failed) return failed;

  const outlineRes = await runVok(["outline", checked.value], cwd);
  const outlineFailed = checkCommandFailure(outlineRes, "outline");
  if (outlineFailed) return outlineFailed;

  const diagParts = [checkRes.stdout.trim(), checkRes.stderr.trim()].filter((s) => s !== "");
  const outlineText = outlineRes.stdout.trim() || outlineRes.stderr.trim();
  const payload: Record<string, unknown> = {
    file: checked.value,
    ok: checkRes.code === 0,
    diagnostics: diagParts.join("\n"),
    outline: outlineText,
  };

  if (typeof args.symbol === "string" && args.symbol.trim() !== "") {
    if (args.symbol.includes("\0")) return failureResult("symbol must not contain null bytes");
    const words = args.symbol.trim().split(/\s+/);
    if (words.some((w) => w.startsWith("-"))) return failureResult("symbol words must not start with '-'");
    const ctxRes = await runVok(["context", checked.value, ...words], cwd);
    const ctxFailed = checkCommandFailure(ctxRes, "context");
    if (ctxFailed) return ctxFailed;
    if (ctxRes.stdout.trim() !== "") {
      payload.context = ctxRes.stdout.trim();
    } else if (words.length === 1) {
      const docRes = await runVok(["doc", words[0]], cwd);
      if (docRes.spawnError === "" && !docRes.timedOut && !docRes.truncated && docRes.code === 0 && docRes.stdout.trim() !== "") {
        payload.doc = docRes.stdout.trim();
      }
    }
  }

  return { content: [{ type: "text", text: JSON.stringify(payload) }], isError: false };
}

function send(message: Record<string, unknown>): void {
  if (!process.stdout.writableEnded) {
    process.stdout.write(`${JSON.stringify(message)}\n`);
  }
}

function sendResult(id: string | number | null, result: unknown): void {
  send({ jsonrpc: "2.0", id, result });
}

function sendError(id: string | number | null, code: number, message: string): void {
  send({ jsonrpc: "2.0", id, error: { code, message } });
}

function isRpcId(value: unknown): value is string | number | null {
  return value === null || typeof value === "string" || typeof value === "number";
}

async function dispatch(raw: unknown): Promise<void> {
  if (raw === null || typeof raw !== "object" || Array.isArray(raw)) {
    sendError(null, -32600, "Invalid Request");
    return;
  }
  const req = raw as JsonRpcRequest;
  const hasId = req.id !== undefined;
  const id: string | number | null = isRpcId(req.id) ? req.id : null;

  if (req.jsonrpc !== "2.0" || typeof req.method !== "string" || (hasId && !isRpcId(req.id))) {
    sendError(id, -32600, "Invalid Request");
    return;
  }

  // Notifications carry no id and receive no response per JSON-RPC 2.0.
  if (!hasId) return;

  const params =
    req.params && typeof req.params === "object" && !Array.isArray(req.params)
      ? (req.params as Record<string, unknown>)
      : {};

  if (req.method === "initialize") {
    const requested = typeof params.protocolVersion === "string" ? params.protocolVersion : DEFAULT_PROTOCOL;
    const negotiated = SUPPORTED_PROTOCOLS.includes(requested) ? requested : DEFAULT_PROTOCOL;
    sendResult(id, {
      protocolVersion: negotiated,
      capabilities: { tools: {} },
      serverInfo: { name: "vok", version: serverVersion() },
    });
    return;
  }

  if (req.method === "ping") {
    sendResult(id, {});
    return;
  }

  if (req.method === "tools/list") {
    sendResult(id, { tools: TOOLS });
    return;
  }

  if (req.method === "tools/call") {
    const name = typeof params.name === "string" ? params.name : "";
    const toolArgs =
      params.arguments && typeof params.arguments === "object" && !Array.isArray(params.arguments)
        ? (params.arguments as Record<string, unknown>)
        : {};
    if (name === "check") {
      sendResult(id, await handleCheck(toolArgs));
      return;
    }
    if (name === "test") {
      sendResult(id, await handleTest(toolArgs));
      return;
    }
    if (name === "explain") {
      sendResult(id, await handleExplain(toolArgs));
      return;
    }
    sendError(id, -32602, `Unknown tool: ${name}`);
    return;
  }

  sendError(id, -32601, `Method not found: ${req.method}`);
}

process.stdout.on("error", (err: NodeJS.ErrnoException) => {
  if (err.code === "EPIPE") process.exit(0);
});

const rl = readline.createInterface({ input: process.stdin, crlfDelay: Infinity });
let chain: Promise<void> = Promise.resolve();

rl.on("line", (line: string) => {
  const trimmed = line.trim();
  if (trimmed === "") return;
  chain = chain
    .then(async () => {
      let parsed: unknown;
      try {
        parsed = JSON.parse(trimmed);
      } catch {
        sendError(null, -32700, "Parse error");
        return;
      }
      await dispatch(parsed);
    })
    .catch((err: unknown) => {
      sendError(null, -32603, err instanceof Error ? err.message : String(err));
    });
});

rl.on("close", () => {
  void chain.finally(() => {
    // Wait for buffered stdout responses to flush before exiting.
    process.stdout.end(() => {
      process.exit(0);
    });
  });
});
