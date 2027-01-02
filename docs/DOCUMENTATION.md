---
nav: hidden
description: Documentation ownership, canonical pages and update rules.
---
# Documentation contract

This directory has one owner for every fact. The public index is [`README.md`](README.md).

## Page roles

| Role | Audience | Owns | Does not own |
| --- | --- | --- | --- |
| Learn | A new developer | A linear first success and complete labs | API rules or implementation details |
| Guide | A developer completing a task | A working procedure from inputs to a result | Exhaustive declarations or internal invariants |
| Reference | A developer checking an exact fact | Language, SQL, settings and public declarations | Tutorials, design rationale or benchmark claims |
| Internals | A maintainer changing Vok | Architecture, invariants, ownership and limits | User onboarding and duplicated API tables |
| Operations | A reviewer checking a result | Measured results | Unmeasured claims and implementation specifications |

The same rule is never copied between roles. A page may explain a concept briefly, then link to its owner.

`README.md` is the public router. `why-vok.md` owns design rationale and cross-language architectural trade-offs. `production.md` owns pre-1.0 maturity boundaries, production deployments, and early-adopter support. `quickstart.md` is the first-success page and `learning.md` is the learning layer with the paths and labs; `examples/README.md` is the one index of the examples. `labs/` contains only complete, runnable walkthroughs; it is not another API or architecture layer.

## Canonical ownership

| Subject | Canonical page | Supporting pages |
| --- | --- | --- |
| Design rationale and language comparisons | [`why-vok.md`](why-vok.md) | [`internals/platform.md`](internals/platform.md), [`operations/benchmarks.md`](operations/benchmarks.md) |
| Pre-1.0 maturity, production deployments and adopter support | [`production.md`](production.md) | [`operations/benchmarks.md`](operations/benchmarks.md) |
| Language meaning and diagnostics | [`reference/language.md`](reference/language.md) | [`guides/language.md`](guides/language.md), [`internals/compiler.md`](internals/compiler.md) |
| Running `main` from source | [`guides/from-source.md`](guides/from-source.md) | `CONTRIBUTING.md` (prerequisites and tests), `bootstrap/README.md` |
| CLI workflow | [`guides/command-line.md`](guides/command-line.md) | [`internals/tools.md`](internals/tools.md) |
| Building CLI tools (`vok/cli`) | [`guides/cli.md`](guides/cli.md) | [`guides/command-line.md`](guides/command-line.md), [`sdk/README.md`](https://github.com/vok-sh/vok/blob/main/sdk/README.md) |
| Editors and the language server | [`guides/editors.md`](guides/editors.md) | [`internals/tools.md`](internals/tools.md), `tools/vscode/README.md` (the extension's store page) |
| `vok agent`, the coding agent | [`guides/agent.md`](guides/agent.md) | `tools/agent`, `ai/agent` |
| `vok crew`, several agents at work | [`guides/crew.md`](guides/crew.md) | `tools/crew`, `ai/crew` |
| Debugging | [`guides/debugging.md`](guides/debugging.md) | [`internals/tools.md`](internals/tools.md#debugger) |
| Packages and registries | [`guides/packages.md`](guides/packages.md) | [`reference/settings.md`](reference/settings.md) |
| VHTML syntax | [`reference/vhtml.md`](reference/vhtml.md) | [`guides/app.md`](guides/app.md), [`internals/app.md`](internals/app.md) |
| Web application workflow | [`guides/app.md`](guides/app.md) | [`guides/app-routing.md`](guides/app-routing.md), [`guides/app-forms.md`](guides/app-forms.md), [`guides/app-live.md`](guides/app-live.md), [`guides/app-access.md`](guides/app-access.md), [`guides/app-deploy.md`](guides/app-deploy.md), [`internals/app.md`](internals/app.md) |
| Web app routing, forms, live views, access and deployment | [`guides/app-routing.md`](guides/app-routing.md), [`guides/app-forms.md`](guides/app-forms.md), [`guides/app-live.md`](guides/app-live.md), [`guides/app-access.md`](guides/app-access.md), [`guides/app-deploy.md`](guides/app-deploy.md) | [`guides/app.md`](guides/app.md), [`reference/vhtml.md`](reference/vhtml.md) |
| Web app content, social, sign-in and admission | [`guides/content.md`](guides/content.md), [`guides/social.md`](guides/social.md), [`guides/auth.md`](guides/auth.md), [`guides/admission.md`](guides/admission.md) | [`guides/app.md`](guides/app.md), [`guides/model.md`](guides/model.md) |
| Walkthrough lab (todo application) | [`labs/todo-app.md`](labs/todo-app.md) | [`learning.md`](learning.md), [`guides/app.md`](guides/app.md) |
| Desktop windows and terminal UIs | [`guides/desktop-and-tui.md`](guides/desktop-and-tui.md) | [`guides/app.md`](guides/app.md), [`internals/system.md`](internals/system.md) |
| Built-in formats, 3D and network protocols | [`guides/formats-and-protocols.md`](guides/formats-and-protocols.md) | [`sdk/README.md`](https://github.com/vok-sh/vok/blob/main/sdk/README.md), [`guides/command-line.md`](guides/command-line.md) |
| Docs site to Markdown scraping | [`guides/scrape.md`](guides/scrape.md) | `browser/markdown.vok`, `examples/scrape/main.vok` |
| Localization of pages | [`guides/app.md`](guides/app.md) (procedure), [`reference/vhtml.md`](reference/vhtml.md) (syntax) | [`internals/localization.md`](internals/localization.md) |
| Screen design: parts, tokens, themes | [`guides/design.md`](guides/design.md) | [`app/components/README.md`](https://github.com/vok-sh/vok/blob/main/app/components/README.md), [`reference/vhtml.md`](reference/vhtml.md) |
| Data model and policy | [`guides/model.md`](guides/model.md) | [`guides/data-access.md`](guides/data-access.md) |
| The VokDB server | [`guides/vokdb-server.md`](guides/vokdb-server.md) | [`internals/database.md`](internals/database.md), [`internals/sql-ml.md`](internals/sql-ml.md) |
| Updating from Vok 0.5 to 0.6 | [`guides/update-0-6-0.md`](guides/update-0-6-0.md) | [`reference/typescript.md`](reference/typescript.md) |
| Hardware, GPUs and devices | [`guides/hardware.md`](guides/hardware.md) | [`production.md`](production.md) |
| JavaScript, TypeScript, Python, C and C++ interop | [`guides/javascript-python.md`](guides/javascript-python.md), [`guides/c-cpp.md`](guides/c-cpp.md) | [`internals/vm.md`](internals/vm.md), [`reference/typescript.md`](reference/typescript.md) |
| Local AI: 32 GB VRAM, Muse-Glimmer, multi-user serving, media | [`guides/local-ai-32gb.md`](guides/local-ai-32gb.md), [`guides/muse-glimmer.md`](guides/muse-glimmer.md), [`guides/many-users.md`](guides/many-users.md), [`guides/ai-media.md`](guides/ai-media.md) | [`guides/hardware.md`](guides/hardware.md), [`internals/ai-protocols.md`](internals/ai-protocols.md) |
| LangArena 50-program native comparison | [`guides/langarena.md`](guides/langarena.md) | [`operations/benchmarks.md`](operations/benchmarks.md), `bench/compiler/langarena/README.md` |
| AI model files, APIs and profiling | [`internals/ai-protocols.md`](internals/ai-protocols.md) | [`internals/ai-profiling.md`](internals/ai-profiling.md) |
| Platform concepts and repository structure | [`internals/platform.md`](internals/platform.md), [`internals/repository.md`](internals/repository.md) | [`internals/tools.md`](internals/tools.md) |
| Runtime and system contracts | [`internals/runtime.md`](internals/runtime.md), [`internals/system.md`](internals/system.md) | [`reference/settings.md`](reference/settings.md) |
| Security architecture and threat model | [`internals/security.md`](internals/security.md) | [`SECURITY.md`](https://github.com/vok-sh/vok/blob/main/SECURITY.md), [`internals/system.md`](internals/system.md#isolation), [`internals/agent-isolation.md`](internals/agent-isolation.md) |
| Measuring and improving performance | [`guides/performance.md`](guides/performance.md) | [`internals/runtime.md`](internals/runtime.md) (`profile.vok`) |
| Measurements | [`operations/benchmarks.md`](operations/benchmarks.md) | `bench/*/README.md` |

## Learning policy

[`learning.md`](learning.md) is a learning index, not a second specification. It contains role-based paths and links to the examples index and to complete labs.
Long labs live under [Learning & labs](learning.md), where they can be read and tested as complete documents. Learning
must not contain one-file-per-chapter fragments or restate a complete language, SQL, web, database or runtime reference.
When a lab and a canonical page disagree, the canonical page and its tests win.

Learning covers every platform area through its paths, the examples and complete labs. A subject is represented by a canonical owner or a runnable lab; it is never left as an empty heading or a future promise.

## Updating a page

1. Find the subject owner in the table above.
2. Update the owner and its source-backed example or test. A snippet is complete only when you ran it against the current source; examples that need hardware, model downloads or an external service name that prerequisite on their page.
3. Update supporting pages only with navigation and the smallest context needed.
4. Update `learning.md` if the learning order or a lab changed, and `examples/README.md` if an example changed.
5. Run `bin/vok structure`, `bin/vok test tools/doc` and the tests named by the changed source area.

The repository's source and tests are the authority for current behavior. A benchmark belongs in Operations only when its
corpus, command, machine, date, numerator, denominator and failures are recorded.
