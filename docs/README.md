---
description: "Vok documentation organized by the result you want."
---
# Vok documentation

Choose the page that matches your goal.

| Section | Use it for | Entry point |
| --- | --- | --- |
| Why Vok | Understand why Vok exists, see empirical evidence, and compare it with Mojo, Rust, C++, TypeScript, Python, Julia and others | [Why Vok](why-vok.md) |
| In Production | Check maturity and risks, what runs on Vok at `giz.ai` (GPU inference fleet, 85M+-row warehouse, game servers), and support | [Vok in Production](production.md) |
| Origin essay | Two months building Vok from scratch with a fleet of coding agents | [Two months with a language nobody else uses](https://vok.sh/blog/two-months-with-a-language-nobody-else-uses) |
| Quickstart | Install Vok, then run, test and build a first program | [Quickstart](quickstart.md) |
| Learn | Follow a path by role, run the examples and complete a lab | [Learn Vok](learning.md) |
| Guides | Complete one task, from an empty folder to a result | [Guides](#guides) |
| Reference | Look up an exact rule of the language, SQL, a setting, a command or a declaration | [Reference](reference/README.md) |
| Internals | Change the compiler, runtime, tools or web stack | [Internals](#internals) |
| Operations | Check measured results and release changes | [Operations](#operations) |

## Labs

Each lab is a complete walkthrough that you can run.

- [Todo application](labs/todo-app.md): a typed model, a live page and two tabs that share it.

## Guides

| Your task | Guides |
| --- | --- |
| Try the newest `main` before its release | [Run the newest Vok from source](guides/from-source.md) |
| Write and develop native programs | [Language](guides/language.md), [command line](guides/command-line.md), [build CLIs](guides/cli.md), [editors](guides/editors.md), [coding agent](guides/agent.md), [crew of agents](guides/crew.md), [debugging](guides/debugging.md), [packages](guides/packages.md) |
| Build a web application | [VokApp](guides/app.md), [routing](guides/app-routing.md), [forms](guides/app-forms.md), [live views](guides/app-live.md), [access](guides/app-access.md), [deploy](guides/app-deploy.md), [design screens](guides/design.md), [content & blog CMS](guides/content.md), [social & community](guides/social.md), [accounts and sign-in](guides/auth.md), [admission](guides/admission.md) |
| Build desktop windows and terminal UIs | [Desktop and TUI](guides/desktop-and-tui.md) |
| Use built-in formats, 3D & protocols | [Formats and protocols](guides/formats-and-protocols.md) |
| Turn a docs site into clean Markdown locally | [Docs site to clean Markdown](guides/scrape.md) |
| Compare Vok with C, Rust, Goose and Cypra on 50 programs | [LangArena results](guides/langarena.md) |
| Model and access application data | [Models and policies](guides/model.md), [data access and external databases](guides/data-access.md) |
| Run and operate the VokDB server | [VokDB server guide](guides/vokdb-server.md) |
| Update from Vok 0.5 to 0.6 | [what can break, and how to find it](guides/update-0-6-0.md) |
| Use GPUs, sensors and other devices | [Hardware and devices](guides/hardware.md) |
| Use another language's libraries | [JavaScript, TypeScript and Python](guides/javascript-python.md), [C and C++](guides/c-cpp.md) |
| Choose models, parts and an engine for 32 GB of VRAM and 64 GB of RAM | [Local AI on 32 GB of VRAM](guides/local-ai-32gb.md) |
| Run Muse-Glimmer-1.5-30B on one RTX 5090, for one user or 32 agents | [Muse-Glimmer-1.5-30B on one RTX 5090](guides/muse-glimmer.md) |
| Serve 32 to 256 concurrent users or agents on one RTX 3090, 4090, or 5090 | [Many users or agents at once on one GPU](guides/many-users.md) |
| Compare Vok's native speed against C, Rust, Goose and Cypra | [LangArena (50 programs)](guides/langarena.md) |
| Run AI models locally | [GPU commands and benchmarks](https://vok.sh/inference), [Language model guide](https://vok.sh/docs/platform/llm), [Image, video & media guide](guides/ai-media.md) |

## Internals

| Area | Pages |
| --- | --- |
| Platform and repository architecture | [Platform architecture](internals/platform.md), [repository structure](internals/repository.md) |
| Compiler and language runtime | [Compiler](internals/compiler.md), [runtime](internals/runtime.md), [VM](internals/vm.md) |
| System, security and tools | [System](internals/system.md), [security](internals/security.md), [tools](internals/tools.md), [memory](internals/memory.md), [macOS](internals/macos.md) |
| Web | [Web](internals/app.md), [localization](internals/localization.md) |
| Measurement | [Measure and improve performance](guides/performance.md), [Benchmarks](operations/benchmarks.md) |

## Operations

- [Benchmarks](operations/benchmarks.md): each measured result with its date, machine and method.
- [Vok in Production](production.md): Developer Preview maturity, risk boundaries, live first-party deployments, and issue/enterprise support.
- [Changelog](https://vok.sh/changelog): the release notes of each version.

To change a page, read the [documentation contract](https://github.com/vok-sh/vok/blob/main/docs/DOCUMENTATION.md). Run `bin/vok structure` after a change.
