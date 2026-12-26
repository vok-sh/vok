// SPDX-FileCopyrightText: 2026 Giz Inc.
// SPDX-License-Identifier: Apache-2.0

// MCP integration for VS Code: registers a stdio MCP server definition backed by `out/mcpServer.js` so editor
// agents can call `check`, `test`, and `explain` through the configured `vok` toolchain.
import * as path from "path";
import * as vscode from "vscode";

export const MCP_PROVIDER_ID = "vok.mcp";

interface McpStdioServerDefinitionCtor {
  new (
    label: string,
    command: string,
    args?: string[],
    env?: Record<string, string | number | null>,
    version?: string,
  ): unknown;
}

interface McpProvider {
  onDidChangeMcpServerDefinitions?: vscode.Event<void>;
  provideMcpServerDefinitions(token?: vscode.CancellationToken): unknown[];
}

interface VsCodeMcpRuntime {
  McpStdioServerDefinition?: McpStdioServerDefinitionCtor;
  lm?: {
    registerMcpServerDefinitionProvider?: (id: string, provider: McpProvider) => vscode.Disposable;
  };
}

export function registerMcp(context: vscode.ExtensionContext, vok: () => string): void {
  const api = vscode as unknown as VsCodeMcpRuntime;
  const register = api.lm?.registerMcpServerDefinitionProvider;
  const StdioDef = api.McpStdioServerDefinition;
  if (typeof register !== "function" || typeof StdioDef !== "function") return;

  const didChange = new vscode.EventEmitter<void>();
  const serverScript = path.join(context.extensionPath, "out", "mcpServer.js");
  const version = String((context.extension.packageJSON as { version?: string } | undefined)?.version ?? "0.6.0");

  const provider: McpProvider = {
    onDidChangeMcpServerDefinitions: didChange.event,
    provideMcpServerDefinitions() {
      const folder = vscode.workspace.workspaceFolders?.[0]?.uri.fsPath;
      // In VS Code's extension host, process.execPath is Electron; ELECTRON_RUN_AS_NODE=1 runs it as Node.js.
      const env: Record<string, string | number | null> = {
        ELECTRON_RUN_AS_NODE: "1",
        VOK_BIN: vok(),
        VOK_MCP_VERSION: version,
      };
      if (folder) env.VOK_MCP_CWD = folder;
      return [new StdioDef("Vok", process.execPath, [serverScript], env, version)];
    },
  };

  context.subscriptions.push(
    didChange,
    register(MCP_PROVIDER_ID, provider),
    vscode.workspace.onDidChangeConfiguration((change) => {
      if (change.affectsConfiguration("vok.path")) didChange.fire();
    }),
    vscode.workspace.onDidChangeWorkspaceFolders(() => {
      didChange.fire();
    }),
  );
}
