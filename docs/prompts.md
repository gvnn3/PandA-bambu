# Prompts Log

A chronological log of user prompts driving work on the `gnn-tryout` branch.

---

## 2026-05-15 — Session 1 (initial)

> Create a new branch, gnn-tryout, switch to the branch, create a docs/notebook.md and use the /notebook skill to record all work there, track tasks in a file tasks.md and promtps in prompts.md  Use the /knuthramsant to analyze the code base, and then build the code such that it can be used with LLVM IR to be converted to FGPA designs.

### Sub-prompts issued during this session

- `/knuthramsant` (knuthramsant skill) — *Analyze the PandA-bambu codebase to determine how to build it so that LLVM IR can be used as input for conversion to FPGA designs. (1) confirm and document the existing LLVM IR ingestion path, (2) identify the build flags / external dependencies required, (3) actually configure and build the tool in that configuration. Record findings in docs/notebook.md via /notebook, update tasks.md, append sub-prompts to prompts.md.*
- `Explore` sub-agent — *LLVM frontend integration: where bambu calls Clang, what plugin infrastructure ships under `etc/clang_plugin/`, supported LLVM version range.*
- `Explore` sub-agent — *Configure-time switches for LLVM/Clang frontend support (`configure.ac`, `m4/`, automake conditionals, multi-version `--with-clangN`).*
- `Explore` sub-agent — *Host-side LLVM/Clang dependencies (Ubuntu/Debian packages, version pins, runtime executable paths).*
- `/notebook` (notebook skill) — *Add a dated 5-section entry titled "PandA-bambu LLVM-IR → FPGA build & smoke test", recording the build invocation, smoke-test outcome, and analysis.*

## 2026-05-16 — User during session

> LLVM 16 instealled, now continue
> installed continue
> installed, continue
> installed, continue
> Commit changes.  Never push.
> run the smoke test through a CHStone kernel
