---
description: "Unified platform architecture, single-owner concepts, and end-to-end dataflow across the Vok stack."
---
# Vok platform architecture

Vok provides a vertically integrated native software stack where language semantics, data models, network protocols, user interfaces and devices share a single source of truth. Rather than stitching together external ORMs, serialization schemas, message brokers, and web frameworks, one typed declaration drives the entire lifecycle from disk layout to live browser updates and agent tool invocations.

## Architectural Principles

1. **Single Source of Truth (`Shape`, `Policy`, `Operation`)**: A record definition in `vokmodel` simultaneously defines SQL table schemas, binary wire codecs, form validators, access control policies, and strongly typed agent tool signatures.
2. **One Owner, One Copy**: Every cross-cutting concept has exactly one canonical implementation module enforced by `bin/vok structure` against `structure/concepts`. Higher layers extend or compose the owner module rather than introducing parallel abstractions.
3. **Zero-Copy Native Execution**: Programs compile via LLVM to native machine code (`x86-64` with runtime dispatch for `v2`/`v3`/`v4` SIMD levels, `aarch64`, `riscv64`, and freestanding bare-metal targets) linked against a deterministic C/Vok runtime.
4. **End-to-End Reactivity**: Committed changes of a typed store publish directly to the change feed, streaming incremental DOM patches over [VokApp](app.md) live views without polling.

## End-to-End Stack Dataflow

| Layer | Canonical Package | Responsibility | Primary Internal Reference |
| --- | --- | --- | --- |
| Language & Compiler | `compiler`, `compiler-driver` | Lexing, parsing, ownership/effect checking, LLVM IR emission, and sub-100ms live incremental rebuilds | [Compiler internals](compiler.md) |
| Runtime & OS | `runtime`, `sdk` | Generational precise heap, task scheduler, `io_uring`/libuv I/O, freestanding C library, and per-process isolation and confinement | [Runtime](runtime.md), [Memory](memory.md), [System](system.md) |
| Hardware | `hw` | CPU/cache topology, CUDA/Vulkan/Metal GPU kernels, video codecs and device telemetry | [Hardware guide](../guides/hardware.md) |
| Data model | `model` | Typed shapes, policies, multi-dialect SQL parsing and typed data access over SQL stores | [VokApp internals](app.md) |
| VokApp & Browser | `app`, `browser` | `.vhtml` server-rendered & live views, design system tokens, terminal and window front ends, and zero-syscall HTML/CSS layout engine | [VokApp internals](app.md), [VHTML reference](../reference/vhtml.md) |
| Polyglot VM | `vm`, `vm-lua` | JS/TS/Python/Wasm/Lua virtual machines and CPython/N-API coroutine bridges | [VM internals](vm.md) |

## Shared Platform Concepts

The table below is generated and verified by `bin/vok structure --doc` from `structure/concepts`. Defining any reserved type or calling any reserved constructor outside its owner file fails the structural check.

<!-- structure:concepts -->

| Concept | Owner file | What it is | Names reserved to it |
| --- | --- | --- | --- |
| `Policy` | `model/policy.vok` | Grants and the row and field rules that the data layer enforces (the one list of who may do what) | `Policy` |
| `Operation` | `model/model.vok` | Every change as a typed input and result with risk, idempotency, approval, audit and meter | `Operation` |
| `Shape` | `model/model.vok` | The one type source that a table, a form and a view all follow | `Shape` |
| `HTTP server` | `app/app.vok`, `sdk/net/http.vok`, `sdk/net/tls.vok` | The one HTTP server loop: VokApp serves, on the standard library server. A hosted app does not write a second loop | `HttpServer` |
| `TLS` | `sdk/net/tls.vok` | TLS for clients and servers, and its certificate chain and keys | `Tls`, `TlsStream`, `TlsServer` |
| `QUIC` | `sdk/net/quic.vok` | The QUIC transport (RFC 9000) under HTTP/3: endpoints, connections, streams and packet protection | `initialSecrets` |
| `Loss recovery` | `sdk/net/recovery.vok` | RTT estimation, loss detection timers and NewReno congestion control, for QUIC | `newPath`, `probeTimeout`, `lossDelay` |
| `Build slots` | `tools/cli/slots.vok` | The machine's build admission: the slots file reader, the slot kinds and the local slots that a build holds | `slotWords`, `slotKind`, `localSlots`, `holdSlot` |
| `Store eviction` | `tools/cli/files.vok` | The one eviction policy of the machine store ($VOK_CACHE): seven days unused, at most once a day | `pruneArtifacts`, `pruneEntries` |
| `Unit key` | `tools/cli/build.vok` | The key of a compiled program or unit in the store: its sources, the toolchain and the link recipe | `unitKey` |
| `Shared-cache signature` | `tools/cli/buildstore.vok` | The signature of a store entry that another machine may use (VOK_SHARED_CACHE, VOK_TRUSTED_KEYS) | `sharedMessage`, `signBuilt`, `verifyShared` |
| `Program link` | `tools/cli/build.vok` | Linking IR and objects into an executable for one target and profile | `linkParts` |
| `SQL identifier` | `sdk/core/text.vok` | One SQL delimited identifier: the name quoted, with its embedded quotes doubled | `quoteIdentifier` |
| `Hex` | `sdk/core/text.vok` | Lowercase hexadecimal of bytes, and its strict decoder | `hexEncode`, `hexDecode` |
| `Aggregate names` | `model/sql/aggnames.vok` | Which SQL function names are aggregates: the parser, the binder and the catalog checks read them here | `isAggregate`, `isAggregateCall` |
| `Integer parsing` | `sdk/core/text.vok` | Strict decimal and radix integer parsing: each text is ok, invalid or overflow, never a guess | `parseI64`, `parseRadix` |
| `Nearest-rank quantile` | `sdk/core/stats.vok` | Nearest-rank percentile of sorted integer timings (p50, p95, p99) | `nearestRank`, `percentileI64` |
| `Decimal rounding` | `sdk/core/text.vok`, `vm/format.vok` | Exact binary-to-decimal fixed-point rounding (ties to even or away from zero) | `exactFixed`, `fixedText` |
| `Float formatting` | `sdk/core/text.vok`, `vm/format.vok` | Python repr(float), exact scientific (%e) and general (%g) float formatting | `pyFloat`, `scientific`, `general` |
| `Date and time format` | `sdk/core/time.vok` | A time as text in a format string, and the reverse: formatTime and parseTime of the one time module | `formatTime`, `parseTime` |
| `HTTP date` | `sdk/net/http.vok` | The HTTP date of RFC 9110 (IMF-fixdate, RFC 850 and asctime): one writer and one parser | `httpDate`, `parseHttpDate` |
| `Expression SQL` | `model/sql/render.vok` | A syntax tree printed as SQL text of a dialect, with the values bound as parameters | `mutation`, `bound`, `boundMutation`, `expressionText`, `boundCondition` |
| `HTML text` | `sdk/format/html.vok` | The Html value, and the escaping of text and attribute values that every HTML writer shares | `Html`, `escape`, `unescape` |
| `HTML parser` | `browser/html.vok` | HTML bytes to a Document in one pass, and the serializer back to HTML | `documentSource`, `documentEncoding`, `serialize` |
| `CSS sheet` | `browser/css.vok` | CSS text to a Sheet: rules with their selectors, declarations and media conditions | `Declaration`, `Rule`, `declarations` |
| `CSS tokens` | `browser/syntax.vok` | CSS Syntax 3 tokens: the one tokenizer, and the token walks that the later stages share | `Token`, `tokenize` |
| `CSS selector` | `browser/selector.vok` | Selectors (Selectors Level 4) compiled once to flat parts, and matched against the document | `Selector`, `parseList`, `matches`, `query`, `matchesText` |
| `DOM` | `browser/dom.vok` | The document as flat columns of nodes and atoms, with the input edits and text steps of a page | `Edit`, `Step` |
| `Content CMS` | `app/content/main.vok`, `app/content/model.vok`, `app/content/db.vok`, `app/content/syndication.vok`, `app/content/editor.vok` | The one CMS, blog and documentation engine: files, VokDB and hybrid collections, frontmatter, feeds and SEO metadata | `ContentItem`, `ContentRevision`, `PageMeta`, `ArticleMeta` |
| `Social engine` | `app/social/main.vok`, `app/social/model.vok`, `app/social/views.vok`, `app/social/widget.vok` | The one target-polymorphic social and SNS engine: profiles, comments, reactions, configurable view counts, spaces and follows | `TargetCount`, `ViewStat`, `ViewConfig`, `SpaceMember` |
| `Raw memory` | `runtime/**`, `sdk/core/native.vok`, `sdk/core/linux-abi.vok`, `sdk/core/pty-os.vok`, `vm/heap.vok`, `vm/object.vok` | Memory by its address and machine operations: the floor below the bounds checks. Everything above works on bytes, or on the bounded views of vok/layout | `vok/target` |
| `Turn undo` | `ai/agent/session.vok` | In-place per-turn workspace checkpoints (private temporary GIT_INDEX_FILE trees or bounded non-git blobs) and multi-turn files/talk rewind with strict user-edit refusal | `TurnUndo`, `TurnHandle`, `RewindScope`, `RewindResult` |
| `Process` | `sdk/core/system.vok`, `sdk/core/process.vok` | Process inspection, identity (pid + OS creation stamp), liveness, descendant trees, and identity-verified process-tree termination | `ProcessIdentity`, `ProcessInfo`, `StopProcessOptions`, `parseLinuxProcStat` |
| `Git` | `sdk/core/git.vok` | Safe git command execution: scrubbed GIT_* environment, disabled hooks and prompts by default, optional private index, literal pathspecs, and bounded capture | `GitOptions`, `SCRUBBED_GIT_ENV`, `cleanGitEnvironment` |
| `OAuth server` | `sdk/net/oauth.vok` | Shared OAuth 2.1 authorization server core: PKCE S256, secret digest checks, user codes, redirect validation, DCR, authorization code validation, and refresh rotation decisions | `AuthorizationCode`, `RefreshPolicy`, `validateAuthorizationCode`, `evaluateRefresh`, `evaluateSpentReplay` |
| `Agent command policy` | `ai/agent/policy.vok`, `ai/agent/policy_shell.vok` | Shell tool/argument extraction, shell consequence (delete/send/HTTP/script/SQL/nested payloads), and local-URL/external-origin classification | `isShellToolName`, `isWorkspaceFileTool`, `extractShellCommand`, `shellConsequence`, `isLocalUrl`, `externalUrlOrigin` |
| `Local state` | `sdk/core/local.vok` | User home and XDG/platform app folders, atomic mode-0600 private files, verified mode-0700 state directories, OS flock locks, and owner-tokened directory locks with process-identity dead-owner detection | `userHome`, `userFolder`, `writePrivateFile`, `openPrivateDir`, `readPrivateFile`, `OwnerLease`, `selfOwnerLease`, `parseOwnerLease`, `isOwnerLeaseDead`, `acquireDirLock`, `releaseDirLock` |
| `Bounded cache` | `sdk/core/cache.vok` | Bounded in-memory key-value map caches with optional TTL expiry, expired pruning before oldest-entry eviction, and predicate invalidation | `BoundedCache` |
| `Random hex` | `sdk/core/crypto/provider.vok`, `sdk/core/crypto.vok` | Cryptographically random lowercase hexadecimal tokens from the OS CSPRNG (panicking and fallible forms) | `randHex`, `randomHex`, `tryRandomHex` |
| `Control characters` | `sdk/core/text.vok` | Detection of ASCII C0, DEL, UTF-8 C1 (U+0080..U+009F), and optional space control characters | `hasControlChars`, `hasControlBytes` |

<!-- /structure:concepts -->
