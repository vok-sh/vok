---
description: "Use vok crew: keep coding agents at work in your folders, see what each one does, and choose the account it uses."
---
# A crew of coding agents

`vok crew` keeps several coding agents at work, each in a folder of its own. It starts them in terminals that stay when
you close yours, shows what each one does and how much of your limits is left, and gives you one place to read and to
answer them. It is a preview: its settings can still change.

It runs the agents that you installed and signed in to: Codex, Claude Code, Antigravity and OpenCode. It changes nothing
in them, and gives them no more rights: an agent asks before it acts, or does not, as its own settings say. A question
waits on its screen until you answer it.

## Start

```sh
cd my-project
vok crew init
vok crew show
vok crew start my-project
```

`init` looks at the folder and writes the settings to `~/.config/vok/crew.json`; `--dry-run` only prints them. When the
folder has no GitHub remote, or `gh` is not installed or signed in, it also writes a first task to `.crew/issues/001-first-task.md`
(excluded locally in `.git/info/exclude` so `git status` stays clean).
Read that task before you start: `start` tells the agent to do its most urgent task, run the tests and commit.

A worker is one agent in one folder, and has the name of that folder. `show` lists the workers and changes none of them. To read your
limits it asks the agents' own programs. Under ALARMS it names also the agents that you started yourself, outside the crew:
it leaves them alone.

```sh
vok crew read my-project                 # what is on its screen
vok crew logs my-project --follow        # scrollback output, or stream live read-only
vok crew send my-project -- "Run the tests first."
vok crew attach my-project               # use its terminal; Ctrl-] leaves it running
vok crew stop my-project                 # end the agent and its terminal; --force also while it works
```

`stop` is the way to end a worker: it stays stopped until `vok crew start`. An agent that you end with `kill` opens again.

## More folders

```sh
vok crew add ../my-website
vok crew start my-website
```

Two agents in one project need a tree each. In the folder of the project, give a name that is no folder yet:

```sh
vok crew add login-page       # a git worktree in ../my-project-trees/login-page, on the branch crew/login-page
vok crew start login-page
vok crew land login-page      # rebase onto the main branch of origin, run the check, push
vok crew remove login-page    # after `stop`: the worker, its tree and its landed branch
```

`land` works for each folder of the crew, and an agent can run it in its own folder without the name. It pushes to the main branch
of `origin` only what is committed and only when the `check` of the worker passes, a shell command in `crew.json` such as
`npm test`. `init` and `add` write the one that they find. Without a check nothing is pushed, unless you add `--force`. Trees of
one project land one after the other. `land --only-sync` only rebases. A conflict changes nothing in the tree; it says how to
resolve it.

A full tick, every five minutes, keeps the trees that `add` made on the main branch while they have no edits and nobody works in them.

`remove` deletes only a tree that `add` made, together with files there that git ignores. It refuses while there is uncommitted
work. With commits that are not landed it needs `--force`, and then their branch stays. The folder of another worker always stays.

## Let it run

```sh
vok crew watch
```

`watch` waits until a worker needs you (a question, an error, a stop), prints what happened and ends; run it again to wait
for the next one.

The terminal keeper, which starts with the first worker, does a `vok crew tick` each minute, and a full one every five
minutes. A full tick starts a worker that has work and no terminal, wakes one that waits, and lets one rest when its limit is nearly used. On an account whose limit it
cannot read, it starts and wakes nobody. `vok crew show` lists what the next one would do.

In tmux there is no keeper, and a keeper that a service manager starts knows no settings. Then run the tick from a timer,
such as this line of `crontab -e` with the full path of your `vok`, or start the keeper with
`--every-minute '["/path/to/vok", "crew", "tick", "--pace-every", "300"]'`:

```
* * * * * /path/to/vok crew tick --pace-every 300
```

`vok crew hold NAME` pauses automatic starts, moves, and session renewals for three hours by default.
A busy worker can finish its current turn. Use `--hours N` to set the duration and `vok crew free NAME` to end it early.
Add `--until-refill` to let a ready account above reserve end the hold early. Use `--for TEXT` to name an account or
engine for that check. It uses the worker's current engine when no account or engine is named.

## A lead

One worker can lead the others. Give its entry in `crew.json` the line `"lead": true`: it then always runs, and each tick tells
it what it must know, in one message.

```sh
vok crew event                           # what happened, and what the lead was told
vok crew event --from ci "The build is red."   # tell it something yourself, or from a script
```

Some events are told at once: a worker that asks a question, has an error or reports that it is blocked, and all that you or
your scripts report. The others, such as a worker that is done or a limit that is used up, wait for the next check, once an hour.
A message never goes into a question, a menu or a line that a person is typing. It waits, and the next tick tries again.

All of this is optional, under `watch` in `crew.json`:

```json
"watch": {
  "checkMinutes": 60,
  "check": "Look at the open tasks. Is each worker on the most important one?",
  "rules": [{"event": "worker-gone", "target": "api", "when": "now"}, {"has": "flaky", "when": "never"}],
  "sources": [{"name": "disk", "run": ["/path/to/check-disk"], "everyMinutes": 10}],
  "person": ["/path/to/notify-me"],
  "personMinutes": 60
}
```

- `check` is a text for each check. Without it a check comes only when there is news.
- `rules` say when an event is told: `now`, `later` or `never`. The first rule that fits decides. `event` is the word in brackets
  in `vok crew event`, `target` what it is about, and `has` a part of its text.
- A source is a program of yours. Each line that it prints, and did not print the last time, is an event.
- `person` is a program that gets a text on its input when the lead takes no message, or stands at a question itself, for
  `personMinutes`, at most once in six hours. Without a lead it gets the events themselves. Crew sends nothing out of your computer by itself.

While you hold or stop the lead yourself, its messages wait and nobody is told of them.

When the keeper and the timer are both gone, no event arrives. `vok crew show` and `vok crew watch` say so when none
came yet or for 15 minutes. One keeper does the ticks of the settings that it was started with: give a second crew a keeper of its own
(`vok crew host use keeper SOCKET --apply`).

## Tasks

The tasks are Markdown files or GitHub issues. The files of all workers are in one folder, `.crew/issues` of the project
where you ran `init`; `worker` says whose a task is:

```markdown
---
title: Fix the sum
worker: my-project
priority: P1
status: open
---
sum.vok prints the wrong sum.
```

`priority` is P0 (first) to P3, and `status` is `open`, `doing` or `closed`. `show` warns about a task with an unknown
worker or priority.

With `vok crew init --issues github`, crew reads the open issues of the repository through `gh`. The labels
`worker:NAME`, `priority:P0` to `priority:P3`, and `doing` say whose a task is, how urgent, and that it is under way.

## Accounts

A worker uses the account that you gave it, and stays there. When you have more than one subscription to a service, add
them and choose:

```sh
vok crew accounts                        # your accounts, what is left, and when it returns
vok crew accounts add claude             # sign in to one more
vok crew account my-project claude2      # this worker uses it from now on
```

`account` opens the worker again on that account, also after you stopped it. The new account must be of the program that the worker runs. `vok crew move my-project claude` changes the program: it
names an engine, which is an agent on one of your accounts. `init` makes one for each program that it finds, and
`engines` of a worker in `crew.json` lists those it may use.

At a limit, a worker can go on with another service of that list. It does not change to another account of
the same service by itself, unless you allow that for the service with `vok crew accounts auto PROGRAM on`. The terms of
each service apply to you, and some forbid getting around limits: read them first.

## Terminals

The terminal keeper holds the terminals of the workers. It starts with the first worker and runs until you stop it:
`vok crew keeper status [SOCKET]` (showing live sessions and per-session holders) and `vok crew keeper stop [SOCKET]`, which refuses while a worker runs.
`--force` stops only the keeper, and the next command or tick starts it again; end the workers with `vok crew stop NAME --force`.

Each terminal has a process of its own, so a restart of the keeper ends no worker; when the keeper itself is gone, the next
`vok crew` command or tick starts it again. When something kills the
agent, for example because memory ran out, its terminal opens again within a minute with the same conversation, and the
agent is told to look at what it was doing and to finish it. An agent that ends by itself, or that you stop, stays ended. So
does one that is killed in its first ten seconds, or a fourth time in an hour.

On Linux with systemd each worker also has a memory room, which it shares with all that it starts. Work that needs more ends
there, the tools before the agent, and the other workers do not notice. The room is half of the memory of the computer;
`"memoryRoomGiB": 12` in `crew.json` sets another size, and `0` sets no limit. Elsewhere there is no room, and in tmux
neither a room nor a new start.

To point `crew.json` at another keeper socket or switch to tmux, run `vok crew host use keeper [SOCKET] --apply` or `vok crew host use tmux --apply`.

For agy and opencode, `init` sets `"connection": "acp"`: crew talks with the agent over its official Agent Client Protocol
server and shows the conversation in the terminal. A question of the agent waits for the number that you type after
`vok crew attach`; Esc stops a turn. `"connection": "terminal"` runs the agent with its own screen instead.

`vok crew help` lists all commands.
