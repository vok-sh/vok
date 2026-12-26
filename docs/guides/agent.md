---
description: "Use vok agent: a coding agent in the terminal or in your editor, with the model you choose."
---
# Coding agent

`vok agent` works on the code of a folder with a model that you choose. It reads, searches and changes files, runs
commands, keeps a plan for longer work, and searches the web. It is a preview: its options can still change.

## Choose a model

The agent needs a model that can call tools, behind an OpenAI-compatible address. Set it once:

```sh
export AI_URL=https://openrouter.ai/api/v1
export AI_API_KEY=your-key
export AI_MODEL=provider/model
```

Or use a model that [`vok serve`](https://vok.sh/inference) runs on your computer. The agent looks for it at
`http://127.0.0.1:8000/v1`; `--url` names another address:

```sh
vok agent --model NAME
```

`--api-key-file FILE` reads the key from a file. `AI_EFFORT=low` asks a reasoning model to think less and answer sooner.

## Give it work

```sh
cd my-project
vok agent "sum.vok prints the wrong sum. Fix it."
```

With a task, the agent works, reports and exits. Without one it is a conversation: `/help` lists its commands. While it
works, type a message to steer it, or `/stop` (Ctrl-C) to stop it.

`vok agent --undo` takes back the file changes of the last turn. It does not take back what a command did elsewhere.

The agent reads `AGENTS.md` and `CLAUDE.md` from your folder up to the root of its Git repository. Write there what it
must know about your project.

## What it may do without asking

| Action | Default |
| --- | --- |
| Read and change files in the folder | allowed |
| Run a command in the sandbox | allowed |
| Delete files, write outside the folder, use the network or search the web | asks |

The sandbox lets a command write only in the folder and in temporary folders, and gives it no network. With a task and no
terminal to ask in, the agent refuses what it would ask for and tells you the option to add. Allow an action for one run:

```sh
vok agent --allow net "Update the dependencies and run the tests."
```

`--allow` takes `net`, `delete`, `external`, `mcp`, `bash:PATTERN` or `all`, and may be repeated. To keep a rule, write it
to `~/.config/vok/agent.json` (`%APPDATA%\vok\agent.json` on Windows):

```json
{ "permissions": [{ "action": "net", "resource": "*", "effect": "allow" }] }
```

An effect is `allow`, `ask` or `deny`. A project's own `.vok/agent.json` can make the rules stricter; it can allow
something only with `--trust-project-config`.

## Come back to a conversation

`vok agent --continue` goes on with the latest conversation of the folder. `--sessions` lists all of them,
`--search TEXT` finds one, and `--session ID` opens it. They stay on your computer.

## Use it from an editor or a program

`vok agent --acp` speaks the [Agent Client Protocol](https://agentclientprotocol.com) on standard input and output. Name
that command as a custom agent in an editor that supports the protocol.

`vok agent --json "TASK"` prints one JSON event a line for scripts. `vok agent --help` lists every option.
