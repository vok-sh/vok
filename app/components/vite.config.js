// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// One ES module, and its style sheet, for each enhancement (Server.enhancement / Application.enhanceElement):
// VOK_ELEMENT=chart builds dist/chart.js, desktop builds dist/desktop.js, terminal builds dist/terminal.js,
// voice builds dist/voice.js, and writes dist/manifest.json with input and output SHA-256 digests.
import { createHash } from "node:crypto";
import { readdirSync, readFileSync, statSync, writeFileSync } from "node:fs";
import { join, relative } from "node:path";
import { defineConfig } from "vite";

const entry = process.env.VOK_ELEMENT;
if (!["chart", "desktop", "terminal", "voice"].includes(entry)) throw new Error("Set VOK_ELEMENT to chart, desktop, terminal or voice");

function sha256(path) {
  return createHash("sha256").update(readFileSync(path)).digest("hex");
}

function walkFiles(dir, out = []) {
  for (const name of readdirSync(dir).sort()) {
    const full = join(dir, name);
    if (statSync(full).isDirectory()) walkFiles(full, out);
    else out.push(full);
  }
  return out;
}

function manifestPlugin() {
  return {
    name: "vok-components-manifest",
    closeBundle() {
      const root = import.meta.dirname;
      const inputFiles = [
        "package.json",
        "pnpm-lock.yaml",
        "vite.config.js",
        "vok-grid.js",
        ...walkFiles(join(root, "src")).map((p) => relative(root, p).replaceAll("\\", "/")),
      ].sort();
      const inputs = {};
      for (const rel of inputFiles) inputs[rel] = sha256(join(root, rel));
      const distDir = join(root, "dist");
      const outputs = {};
      for (const name of readdirSync(distDir).sort()) {
        if (name === "manifest.json") continue;
        const full = join(distDir, name);
        if (statSync(full).isFile()) outputs[name] = sha256(full);
      }
      writeFileSync(join(distDir, "manifest.json"), JSON.stringify({ inputs, outputs }, null, 2) + "\n");
    },
  };
}

export default defineConfig({
  // A library may read NODE_ENV: production.
  define: { "process.env.NODE_ENV": JSON.stringify("production") },
  plugins: [manifestPlugin()],
  build: {
    emptyOutDir: entry === "chart",
    lib: { entry: `src/${entry}.js`, formats: ["es"], fileName: () => `${entry}.js`, cssFileName: entry },
    target: "es2022",
    // One file: the shell serves a single module, so lazy chunks go inline.
    rollupOptions: { output: { inlineDynamicImports: true } },
  },
});
