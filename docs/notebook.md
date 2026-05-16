# Laboratory Notebook — PandA-bambu

A dated, scientific-format log of experiments run on this branch. Each entry follows the five-section convention used by the `/notebook` skill: **Hypothesis → How → Observations → Data Analysis → Future Ideas**.

# Table of Contents

1. [EXPERIMENT 16 May 2026 PandA-bambu LLVM-IR → FPGA build & smoke test](#16-may-2026) :complete:

---

# EXPERIMENT 16 May 2026 PandA-bambu LLVM-IR → FPGA build & smoke test :complete:

## 1. Hypothesis

PandA-bambu already supports LLVM IR as input via its bundled, version-specific Clang plugin tree. If a supported Clang is installed alongside the documented build dependencies, the existing autotools build should produce a `bambu` that accepts a hand-written `.ll` and emits synthesizable Verilog — with **no source-code changes**.

## 2. How

- **Equipment:** x86_64, Ubuntu 24.04 (Noble), 8 logical cores.
- **Software:**
  - PandA-bambu @ revision `c2ba6936` on branch `gnn-tryout` (forked from `main`).
  - Clang/LLVM **16.0.6** (Ubuntu package `clang-16`, `libclang-16-dev`, `llvm-16-dev`).
  - Boost 1.83, libxml2, libmpfr, libmpfi, libglpk, libbdd, autoconf-archive, doxygen, graphviz, verilator (all from Ubuntu noble).
  - Host gcc/g++ 13.x.
- **Benchmarks:** A single trivial kernel `unsigned add(unsigned, unsigned)` (`docs/llvm_ir_smoke/adder.c`) hand-lowered to LLVM IR (`adder.ll`).

### Key commands

```bash
# 1. Branch and bootstrap
git checkout -b gnn-tryout
make -f Makefile.init                              # autoreconf → ./configure
git submodule update --init ext/pugixml ext/abseil/abseil-cpp

# 2. Install deps (sudo, user-driven)
sudo apt install -y clang-16 libclang-16-dev llvm-16 llvm-16-dev \
    libboost-all-dev liblzma-dev libmpc-dev libmpfr-dev libmpfi-dev \
    libglpk-dev libbdd-dev autoconf-archive doxygen graphviz verilator

# 3. Out-of-tree configure + build + install
mkdir obj && cd obj
../configure --prefix=/home/gnn/.local/panda \
    --enable-bambu --enable-opt --enable-release \
    --with-clang16=/usr/bin/clang-16
make -j$(nproc) && make install

# 4. Generate IR and feed it to bambu
clang-16 -emit-llvm -S -O1 -o adder.ll adder.c
/home/gnn/.local/panda/bin/bambu \
    --top-fname=add --compiler=I386_CLANG16 adder.ll
```

## 3. Observations

| Phase | Result | Notes |
|-------|--------|-------|
| autoreconf | OK | warnings on user-var `CFLAGS` overrides, non-fatal |
| submodule init | OK | `pugixml`, `abseil-cpp` |
| `./configure` (first try) | **FAIL** | `boost ≥ 1.48` missing |
| `./configure` (after deps) | OK | clang-16 detected, all 8 plugin slots populated |
| `make -j8` | OK | ~10 min wall time, **no errors** |
| `make install` | OK | populated `/home/gnn/.local/panda/{bin,share}` |
| bambu first run | **FAIL** | `Error in opening …/share/panda/design_flows/technology/C_COMPLEX_IPs.data` (run before `make install`) |
| bambu re-run (installed) | OK | exit **0**, produced `add.v` (**230 lines** Verilog) |

Configure-log highlights confirming the Clang frontend was wired in:

```
looking for clang 4.0 … 13.0 … 16.0
llvm cxxflags...-I/usr/lib/llvm-16/include -std=c++17 …
Creating config_headers/config_I386_CLANG16_{EMPTY,SSA,SSACpp,
  EXPANDMEMOPS,GEPICANON,CSROA,TOPFNAME,ASTANALYZER}_PLUGIN.hpp
```

End-of-HLS report for `add`:

```
Minimum number of cycles: 1
Maximum number of cycles: 1
Bound operations: 4/4
Number of modules instantiated: 4
Total estimated area: 34
Estimated number of DSPs: 0
Total number of flip-flops: 0
```

## 4. Data analysis

- **LLVM-IR ingestion is a first-class entry point**, not an add-on. `src/Parameter.cpp` matches `.ll` → `Parameters_FileFormat::FF_LLVM`; from there `src/wrapper/compiler/compiler_wrapper.cpp::FillTreeManager` invokes `llvm-link-16` + `opt-16` while loading bambu's 8 plugin `.so`s (`etc/clang_plugin/`), then runs `dumpGimple` → `src/parser/compiler/parse_tree.cpp::ParseTreeFile` → internal `tree_manager` → HLS pipeline → Verilog/VHDL.
- **No code changes were required.** "Build the code so it can be used with LLVM IR" turns out to be a *configuration + dependency* problem, not a source problem.
- The build correctly auto-enables the Clang frontend whenever it finds a supported clang. The `--with-clangN=<path>` switch was redundant here (clang-16 was already in `$PATH`), but explicit pinning is the principled choice on a multi-clang host.
- **Ubuntu 24.04 friction**: the distro's default `clang` is **18**, but bambu hard-caps at **17** (`configure.ac:` `MAX_CLANG_VERSION` clamp to 17.0.0). Worse, the actually-supported set is `{4..13, 16, vvd}` — so on Noble you must explicitly `apt install clang-16` or build a custom Clang. Anyone who tries the obvious `apt install clang` first will silently end up without a usable LLVM frontend.
- **`make install` is mandatory** to run bambu against a real design — technology data lives only in `$prefix/share/panda/…`, and there is currently no `--share-dir` flag to override.

## 5. Ideas for future experiments

- Port the `etc/clang_plugin/` API uses to **Clang 17** (just inside the version cap; AC macro is missing) and **Clang 18** (Noble default; requires cap bump and API porting).
- Add a `--with-data-dir=<path>` to bambu so it can run from the build tree, shortening the dev/test loop and unblocking CI without an install step.
- Add a regression under `panda_regressions/` parameterized by Clang version that runs `.ll → bambu → .v` end-to-end so future commits cannot silently break LLVM-IR ingestion.
- Exercise the **multi-file LTO** path (`enable_LTO = is_clang && multi_source` in `compiler_wrapper.cpp`) by linking two `.ll`s with `llvm-link` before handing them to bambu.
- Drive a real CHStone kernel through both the `.c` path and the `.ll` path and compare area/latency to detect any IR-vs-source QoR regression.
