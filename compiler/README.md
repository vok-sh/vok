# compiler

The Vok compiler (`compiler/` and `compiler/driver/`): lexes, parses, type-checks, verifies ownership and effects, and lowers `.vok` programs and packages to LLVM IR.

```sh
bin/vok bootstrap
bin/vok check FILE.vok
```

## Layout

- `compiler/lexer.vok`, `compiler/tokens.vok`: UTF-8 tokenization, template and markup literal scanning, and token stream representation.
- `compiler/parser.vok`, `compiler/parser_core.vok`, `compiler/parser_markup.vok`, `compiler/parser_test.vok`, `compiler/markup.vok`, `compiler/index.vok`, `compiler/clone.vok`: recursive-descent parser for Vok declarations, statements, expressions, `try`/`finally`/`using` lowering, test syntax, embedded `.vhtml`/JSX markup and directives, arena indices/source-range tables, and AST cloning.
- `compiler/checker_types.vok`, `compiler/checker_places.vok`, `compiler/checker_builtins.vok`, `compiler/checker.vok`, `compiler/checker_calls.vok`, `compiler/checker_stmt.vok`, `compiler/checker_generics.vok`, `compiler/checker_program.vok`, `compiler/types.vok`, `compiler/builtins.vok`, `compiler/heapkey.vok`: type inference, generic instantiation, record/union inhabitation, place/mutation and exhaustiveness analysis, union narrowing, `T throws E` propagation, physical `Ref<T>` key eligibility, and effect verification.
- `compiler/mir.vok`, `compiler/mir_dbm.vok`, `compiler/mir_bounds.vok`, `compiler/mir_places.vok`, `compiler/loop_plan.vok`: flat typed MIR CFG builder/verifier, reference/root/borrow analysis, DBM lattice domain, RPO CFG bounds/range proving, flat MIR place/escape/borrow/move analysis, MIR loop summaries, and loop lowering plans.
- `compiler/ownership.vok`, `compiler/managed.vok`: deterministic reference-counted buffer lifecycle (`vok_rc_retain` / `vok_rc_release`) and precise GC shadow-stack root frame emission for `Ref<T>`.
- `compiler/llvm.vok`, `compiler/llvm_expr.vok`, `compiler/llvm_faults.vok`, `compiler/llvm_loops.vok`, `compiler/llvm_region.vok`, `compiler/llvm_program.vok`, `compiler/emit.vok`, `compiler/ir.vok`, `compiler/runtimecall.vok`: LLVM IR generation (function/statement/control-flow lowering, expression/call/intrinsic/container/SIMD emission, fault pads/recording/trace capture/compaction, loop/tail-recursion lowering, region walk/build specialization, program/library emission drivers) and multi-target ABI emission (`x86-64`, `aarch64`, `riscv64`, `wasm32`, `avr`).
- `compiler/declarations.vok`, `compiler/graph.vok`, `compiler/projection_core.vok`, `compiler/projection_js.vok`, `compiler/projection_dts.vok`, `compiler/projection.vok`, `compiler/facts.vok`: shared declaration/reference reader, canonical graphs, source/JavaScript/`.d.ts` projection, and checked facts for developer tools.
- `compiler/driver/`: the compiler driver (`main.vok`), resident incremental check server (`resident.vok`, `transaction.vok`), diagnostic explanations (`explain.vok`), and IDE/LSP inspection queries (`inspection.vok`).

## Architectural Invariants

- **Zero external dependencies**: `compiler` imports no other package (`depends:` is empty in [structure/packages](../structure/packages)). Its SDK modules are bundled alongside the binary (`compiler/sdk.pin`).
- **Workspace allocation**: The core compiler operates over a flat arena workspace (`compiler/layout.vok`) with explicit memory limits.
- **Bootstrap fixed point**: Any change to `compiler/` must reach a two-stage LLVM IR fixed point via `bin/vok bootstrap`.

## Documentation

- Internals: [Compiler internals](../docs/internals/compiler.md)
- Language specification: [Language reference](../docs/reference/language.md), [TypeScript differences](../docs/reference/typescript.md)
- Repository rules: [Repository structure](../docs/internals/repository.md), [Contributor guide](../AGENTS.md)
