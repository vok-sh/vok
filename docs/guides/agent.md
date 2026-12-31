---
description: "Use vok agent: a coding agent in the terminal or in your editor, with the model you choose."
---
# Coding agent

`vok agent` works on the code of a folder with a model that you choose. It reads, searches and changes files, runs
commands, keeps a plan for longer work, and searches the web. It is a preview: its options can still change.

This guide describes the current `vok agent` on `main`. Earlier releases have fewer options: `vok agent --help` lists
those of your installed binary.

## Choose a model

The agent needs a model that can call tools, behind an OpenAI-compatible address. Set it once:

```sh
export AI_URL=https://openrouter.ai/api/v1
export AI_API_KEY=your-key
export AI_MODEL=provider/model
```

Or use a model that [`vok llm serve`](https://vok.sh/inference) runs on your computer. The agent looks for it at
`http://127.0.0.1:8000/v1`; `--url` names another address:

```sh
vok agent --model NAME
```

`--api-key-file FILE` reads the key from a file. `--effort LEVEL` (`none`, `low`, `medium`, `high`, `xhigh`; overrides
`AI_EFFORT`) controls how hard a reasoning model thinks. When neither is set and the server reports reasoning support,
the agent defaults to `low` so reasoning stays concise and out of the answer.

## Give it work

```sh
cd my-project
vok agent "sum.vok prints the wrong sum. Fix it."
git diff | vok agent "Review this diff for bugs."
echo "Summarize README.md" | vok agent -
vok agent -i screenshot.png "What is broken in this layout?"
vok agent --output-schema schema.json "List open TODOs"
```

With a task, the agent works, reports and exits. Pass `-i`/`--image FILE` (repeatable; PNG, JPEG, GIF, or WebP) or
`--file FILE` to attach images or documents directly, and `--output-schema FILE|JSON` (alias `--json-schema`) to require
validated structured JSON output matching a JSON Schema. When stdin is piped alongside a task, the piped input is attached as
context (bounded to 1 MiB); pass `-` to read the task itself from stdin. Mention workspace files or directories with
`@path` (or `@path:10-25` / `@"path with spaces"`) in a task or conversation to attach bounded contents directly.
Without a task it is a conversation: prefix a line with `!` (for example `!git status`) to run a shell command directly
in the workspace without calling the model (its bounded output is attached to your next turn, and plan mode keeps it
OS-confined read-only); `/help` lists commands including `/diff`, `/review`, `/btw`, `/plan`, `/goal`, `/loop`, `/watches`, `/unwatch`,
`/memory`, `/effort`, `/clear`, `/new`, `/model`, `/session`, `/sessions`, `/search`, `/rename`, `/fork`, `/export`, `/delete`, `/mcp`, `/context`, `/usage`, `/doctor`, `/undo`, `/rewind`,
`/compact`, `/stop`, and `/steer`. Use `/diff [BASE|--staged|--stat]` to inspect current workspace, staged, or branch changes safely formatted
for your terminal, and `/review [BASE|--staged] [-- FOCUS]` to run a focused, OS-enforced read-only code review of
uncommitted or branch changes (edits and mutating commands are refused during the review, and your previous mode is
restored afterward). While it works, type a message to steer it, `/btw QUESTION` for an ephemeral read-only side
question that does not alter conversation history, or `/stop` (Ctrl-C) to stop it. Pass `--plan` (or run
`/plan [on|off|status|TASK]` in a conversation) for OS-enforced read-only plan mode: file edits are refused and shell
commands run read-only until `/plan off`. Use `/effort [none|low|medium|high|xhigh|auto]` to adjust reasoning effort
mid-session, and `/clear` or `/new [TITLE]` to start a fresh conversation while keeping earlier sessions saved. Pass
`--plain` (or `NO_COLOR=1`) for screen-reader output without ANSI escape sequences, and `--doctor` to check the model
endpoint, sandbox, config, MCP servers, context, and session store.

`vok agent --undo` takes back the file changes of the last turn (files only; the turn stays in `/rewind` so you can
still run `/rewind N talk` to trim conversation history too). `vok agent --rewind N[:both|files|talk]` (or `/rewind`
in a conversation) rewinds to before turn `N` across workspace files, conversation history, or both, while refusing to
overwrite files you edited after the turn. It does not take back what a command did outside the workspace.

Pass `-w` or `--worktree[=NAME]` to run a task or conversation inside an isolated Git worktree on branch `vok/NAME`
without touching your current checkout: if the agent makes changes or commits, the worktree and branch are kept and
printed on exit; if nothing changed, the empty worktree is cleaned up automatically.

Pass `--goal` (with optional `--goal-check CMD`, `--max-goal-turns N`, `--max-time DURATION`, and `--max-tokens N`)
or run `/goal [on|off|status|check CMD|TASK]` for autonomous goal mode: the agent keeps working and re-running the
check command inside the sandbox after each turn (feeding failures back) until the check passes, `GOAL_DONE` or
`GOAL_BLOCKED: reason` is reported, repeated failed checks without file changes stop it as unreachable, or a
turn/time/token limit is reached. Pass `--loop INTERVAL` (with optional
`--loop-count N`, e.g. `30s`, `5m`) or run `/loop INTERVAL [Nx] PROMPT` to re-run a check on a recurring interval until
the count finishes or you press Ctrl-C. When the agent sets a watch with `job` (`job_line`, `file`, `timer`, or
`schedule`), an active turn is steered immediately and an idle terminal session wakes automatically without input; use
`/watches` to list active watches and `/unwatch ID` to cancel one.

The agent reads `AGENTS.md` and `CLAUDE.md` from your folder up to the root of its Git repository. Write there what it
must know about your project. It also loads skills (`SKILL.md` in `.vok/skills`, `.agents/skills`, `.claude/skills`, or
your home folder) on demand via `load_skill`, custom prompt commands (`.md` files in `.vok/commands` or
`~/.config/vok/commands`, invoked as `/<name> [args]`), and ships a built-in `review` skill for independent helper-based code
review (find, prove, then report; override it anytime with your own `review` skill). For persistent cross-session notes, use `/memory` (`show`, `add NOTE`, `user NOTE`,
`forget [--user|user] TEXT`, `clear [project|user|all]`, `path`): project notes live in `<repo>/.vok/memory.md` (commit
it to share with teammates or add `.vok/` to `.gitignore` to keep it local) and user
preferences live in `~/.config/vok/memory.md` (`%APPDATA%\vok\memory.md` on Windows), loaded automatically on startup
and updated live when changed.

## What it may do without asking

| Action | Default |
| --- | --- |
| Read and change files in the folder | allowed |
| Run a command in the sandbox | allowed |
| Write outside the folder (sandboxed) | refused (pass `--no-sandbox` to allow with prompt) |
| Delete files, use the network, or search the web | asks |
| Call a tool, read a resource, or get a prompt of an MCP server | asks |

The sandbox lets a command write only in the folder and in temporary folders, hides the rest of your home folder on
Linux (when bubblewrap is available), and gives it no network. Pass `--read DIR` (repeatable) or list `"readRoots"` in
`~/.config/vok/agent.json` to mount extra folders read-only inside the sandbox. With a task and no terminal to ask in,
the agent refuses what it would ask for and tells you the option to add. Allow an action for one run:

```sh
vok agent --allow net "Update the dependencies and run the tests."
```

`--allow` takes `read`, `write`, `bash`, `bash:GLOB`, `external` (`write-outside`, `external_write`), `delete`, `net`, `web`, `mcp`, `mcp:SERVER:TOOL`, or `all` (`*`), and may be repeated (`ACTION:GLOB` narrows an action to matching resources; `mcp:SERVER:*` covers tools, resources, and prompts of that server, while `mcp:SERVER:resource:*` and `mcp:SERVER:prompt:*` narrow to resources or prompts; `web` allows web search and reading without opening shell `net`). To keep a rule or extra read-only folders, write them
to `~/.config/vok/agent.json` (`%APPDATA%\vok\agent.json` on Windows):

```json
{
  "permissions": [{ "action": "net", "resource": "*", "effect": "allow" }],
  "readRoots": ["~/shared-docs"]
}
```

An effect is `allow`, `ask` or `deny`. A project's own `.vok/agent.json` can make the rules stricter; it can allow
something, run hooks, or add `readRoots` only with `--trust-project-config`.

To reduce repetitive prompts without weakening the sandbox, you can opt in to a second-model policy judge via
`--policy-judge MODEL` or `"policyJudge": "MODEL"` in your user `~/.config/vok/agent.json` (off by default; project
`.vok/agent.json` can never enable or name a judge, even with `--trust-project-config`). The sandbox and deterministic
rules still decide first; only default `ask` actions are eligible, and the judge sees only a quoted JSON object of the
action, resource, and (for MCP) arguments (never conversation history or persuading text). Explicit user or project
`ask` rules, resources or decoded JSON arguments over 4 KiB or containing control characters or secrets (masked before
any call), non-allowlisted bash commands (wrappers, interpreters, redirections, heredocs, globs, `$`/subshells, or
non-read-only network commands), deletes outside the workspace, sensitive targets (credentials, `.git/hooks`,
`.git/config`, shell startup files, cron/systemd/autostart, `/proc/*/environ`, browser profiles, and agent/policy
files), and anything forbidden by plan mode are never judged and always prompt. Each allow applies once to those exact
bytes (never saved), is capped at 20 allows per run, fails closed to asking on any error or uncertain verdict, and prints
a visible `[policy-judge allowed ...]` line (including MCP arguments, or `policy_judge` JSON event) so you always see
what was let through.

## Use MCP servers

A [Model Context Protocol](https://modelcontextprotocol.io) server gives the agent more tools. Add one that runs on your
computer, or one at an HTTP address:

```sh
vok agent mcp add everything -- npx -y @modelcontextprotocol/server-everything
vok agent mcp add deepwiki https://mcp.deepwiki.com/mcp
vok agent mcp list
vok agent mcp remove deepwiki
```

A local server is a program with your rights: it runs outside the sandbox. `--env NAME=VALUE` and
`--header 'Name: value'` pass what a server needs. Your servers are in `~/.config/vok/mcp.json`, in the usual
`mcpServers` form; secrets are moved out of it. `vok agent mcp import` offers the servers of other agents, and
`vok agent mcp login NAME` signs in to an HTTP server that asks for it. The token is used for your entry only, never for a
project's or an editor's, and `remove` deletes it.

A project can name servers in `.mcp.json` in the folder where you start the agent. None runs until you allow it: the
agent asks in a terminal, and elsewhere you allow it first. It shows the entry as the file has it. A changed entry asks
again, and a rule you saved for one of its tools holds for that entry only.

```sh
vok agent mcp allow docs
```

The agent sees the names of the servers and reads a tool's description when it needs it. It also lists and reads MCP
resources, gets MCP prompts, and relays server questions (elicitation) to you when running interactively. It asks before
each call; what a server answers is treated as data, not as instructions. A server that does not start costs one line,
not the session. Use `/mcp` in a conversation (or `/doctor` / `--doctor`) to see live MCP server status, tool counts,
and pending project consent. Over ACP the agent also uses the servers that the editor names.

## Lend your computer's coding tools to another agent (Vok MCP)

`vok agent mcp serve --root DIR` (stdio) and `vok agent mcp --http --code DIR` (Streamable HTTP) expose the unified
coding tools over MCP (`read`, `glob`, `grep`, `edit`, `patch`, `write`, `bash`, `job`, and `plan`). Each call names a
`workspace`, a starting folder below `DIR`; a file `DIR/WORKSPACE.md` or `DIR/JOB.md` is its job text.

By default, a signed-in client can do everything that this user can do: commands run directly as the user who started
the server with full network, local services, disk, `HOME`, `PATH`, git config, `gh` sign-in, and GPUs; `read`/edit
tools accept any absolute path; existing git worktrees are used as they are; and no memory, disk, process, or workspace
limits apply unless `--jobs` is given. Process trees of cancelled commands still end with the call, and workspaces stay
bound to the signed-in owner.

Pass `--sandbox` (Linux, needs bubblewrap) to isolate each workspace to its own folder below `DIR`, `DIR/.cache`, and
any `--read` folders with no network, an empty home, and a fixed environment; `--jobs` (10), `--memory` (8192 MB),
`--processes` (512), `--disk` (2048 MB a file and `/tmp`), `--workspace-disk` (4096 MB a workspace), and `--total-disk`
(16384 MB in all) bound sandboxed workspaces and queue them on the host's build slots.

**Known fault in 0.6.6 and 0.6.7:** in an installed Vok, the server with `--sandbox` starts, but each tool call fails with
`cannot open the workspace`. The next version repairs it. Until then, run the server without `--sandbox` in a container, or
in bubblewrap of your own (tried on Ubuntu 24.04 with Vok 0.6.6):

```sh
vok component add ai-agent    # once: there is no network inside
DIR="$HOME/agents"; mkdir -p "$DIR/first"
bwrap --unshare-all --die-with-parent --new-session --cap-drop ALL --clearenv \
  --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib64 /lib64 \
  --proc /proc --dev /dev --tmpfs /tmp --ro-bind "$HOME/.vok" "$HOME/.vok" --bind "$DIR" "$DIR" \
  --setenv HOME "$HOME" --setenv PATH /usr/bin:/bin --chdir "$DIR" \
  "$HOME/.vok/bin/vok" agent mcp serve --root "$DIR"
```

Give your agent the `bwrap` command as a stdio server. The tools then see `DIR`, the system's programs and Vok, but no
network and no other file of your home folder. A file written outside `DIR` is gone when the server ends. All workspaces
below `DIR` share this one sandbox, and it has no memory, disk or process limit.

```sh
# Loopback Streamable HTTP (writes a mode-0600 bearer token to STATE_DIR/mcp-token)
vok agent mcp --http --code DIR --bind 127.0.0.1 --port 8765 --state-dir STATE_DIR

# Outside origin (static bearer disabled; OAuth 2.1 + PKCE S256 + mode-0600 bound PIN)
vok agent mcp --http --code DIR --bind 127.0.0.1 --port 8791 --public-url https://mcp.example.com --state-dir STATE_DIR
```

Over `--http`, `--bind` (default `127.0.0.1`), `--port` (default `8765`), `--public-url` (external origin),
`--state-dir` (OAuth state, lock, bearer token, and pairing PIN files, all mode `0600`), `--token-file` (optional
mode-0600 file or `-` for the loopback bearer token; `--token` is refused), and `--accept-scope` configure transport
and sign-in. Both the MCP client and server implement MCP `2026-07-28` Streamable HTTP (`server/discover`, stateless
`_meta`, `Mcp-Method`/`Mcp-Name`/`Mcp-Param-*` via `x-mcp-header`, `subscriptions/listen` SSE with
`X-Accel-Buffering: no`, and OAuth 2.1 + PKCE S256 + Client ID Metadata Documents) with automatic fallback to earlier
revisions (`2025-11-25` / `2025-06-18`). OAuth 2.1 grants persist in `oauth-state.json` v2 (SHA-256 digests only) and
accept existing `deskact:tools` grants and `dac_` clients without re-sign-in.

## Come back to a conversation

`vok agent --continue` goes on with the latest conversation of the folder. `--sessions` lists all of them,
`--search TEXT` finds one, `--session ID` opens it, `--rename TITLE` renames it, `--fork` branches a copy,
`--export markdown|json` writes it out, and `--delete-session ID` removes it. Inside an interactive conversation,
`/sessions`, `/search QUERY`, `/rename TITLE`, `/fork [TITLE]`, `/export [FILE]`, and `/delete ID` manage sessions
without leaving the terminal. They stay on your computer.

Active sessions on this computer can discover and message each other: `--peers` (or `/peers`) lists active local
sessions, `--send-to ID "MESSAGE"` (or `/msg ID MESSAGE`) sends an informational note, and `/inbox` reads waiting
messages (active turns also receive incoming notes automatically). Peer messages are strictly untrusted information
and never grant permissions or approvals.

## Run a typed multi-helper script

```sh
vok agent script workflow.js --checkpoint run.ckpt.json
```

`vok agent script FILE` runs an isolated JavaScript workflow script that calls typed helper agents via
``await tools.<role>({ prompt, schema?, model?, instructions? })`` backed by the same agent loop and model routing.
Each helper call can validate structured output with `schema` and target a different `model`, and passing
`--checkpoint FILE` persists completed helper steps so re-running the command resumes from where it stopped.

## Use it from an editor or a program

`vok agent --acp` speaks the [Agent Client Protocol](https://agentclientprotocol.com) on standard input and output. Name
that command as a custom agent in an editor that supports the protocol.

`vok agent --json "TASK"` prints one JSON event per line (NDJSON) for scripts. Key event `type` values are:
- `session` (`id`, `cwd`, `model`) — emitted when the session opens.
- `reasoning`, `text` (`text`) — streamed model output.
- `call` (`id`, `name`, `arguments`), `result` / `failed` (`id`, `name`, `text`) — tool execution events.
- `permission` (`action`, `decision`, `reason`) — permission or schema validation decisions.
- `done` (`text`, optional `structured`, `tokens`, `input`, `cached`, `costNanos`) — final turn summary.

With `--output-schema`, read the validated JSON value from the final `done` event's `structured` field (intermediate
`text` events may still stream before the final `done` event):

```sh
vok agent --json --output-schema schema.json "List open TODOs" \
  | jq -c 'select(.type=="done") | .structured'
```

`vok agent --help` lists every option.
