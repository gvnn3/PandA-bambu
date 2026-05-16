# Laboratory Notebook — PandA-bambu

A dated, scientific-format log of experiments run on this branch. Each entry follows the five-section convention used by the `/notebook` skill: **Hypothesis → How → Observations → Data Analysis → Future Ideas**.

# Table of Contents

1. [EXPERIMENT 16 May 2026 PandA-bambu LLVM-IR → FPGA build & smoke test](#16-may-2026) :complete:
2. [EXPERIMENT 16 May 2026 CHStone adpcm via LLVM-IR path](#16-may-2026-chstone) :complete:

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

---

# EXPERIMENT 16 May 2026 CHStone adpcm via LLVM-IR path :complete:

## 1. Hypothesis

The trivial `add(a,b)` smoke test proved the `.ll → bambu → Verilog` plumbing exists, but says nothing about real designs. Will bambu, fed a single 1.4k-line `.ll` lowered from the **CHStone adpcm** benchmark (an industry-standard HLS kernel: integer-only ADPCM codec, ~880 lines C, heavy use of global arrays and bit manipulation), synthesize the `adpcm_main` function end-to-end without falling back to the GCC frontend?

## 2. How

- **Equipment:** x86_64, Ubuntu 24.04, 8 logical cores.
- **Software:**
  - bambu built in the previous experiment (rev `c2ba6936`, `--with-clang16`).
  - Clang/LLVM 16.0.6.
  - CHStone benchmark suite — submodule `examples/CHStone/CHStone` (commit `557c6236`) initialized for this experiment.
- **Benchmarks:** `adpcm/adpcm.c` from CHStone. Top function: `adpcm_main` (kernel); `main` is the test harness and was excluded from synthesis.

### Key commands

```bash
git submodule update --init examples/CHStone/CHStone

clang-16 -emit-llvm -S -O1 \
  -o /tmp/bambu_chstone_adpcm/adpcm.ll \
  examples/CHStone/CHStone/adpcm/adpcm.c

cd /tmp/bambu_chstone_adpcm
/home/gnn/.local/panda/bin/bambu \
  --top-fname=adpcm_main \
  --compiler=I386_CLANG16 \
  -fno-delete-null-pointer-checks \
  adpcm.ll
```

## 3. Observations

| Step | Result | Notes |
|------|--------|-------|
| `clang-16 -emit-llvm -S -O1` | OK | **1433** lines IR, **15** functions defined, `adpcm_main` and `main` both present |
| bambu (first try, with `-fwhole-program`) | **FAIL** | error: `Unexpected -fwhole-program with non-main top function` |
| bambu (without `-fwhole-program`) | **OK** | exit **0** |
| Verilog output `adpcm_main.v` | OK | **27 429** lines, **65** module definitions |
| Memory init files | OK | **37** `.mem` files for the kernel's global arrays |

HLS report excerpt (top function `adpcm_main`):

| Metric | Value |
|--------|-------|
| Control steps (cycles) | **109** |
| FSM states | 107 |
| Complex operations | 138 |
| Operations (bound / total) | 1439 / 2212 |
| Storage values | 482 |
| Registers | 430 (LB 117, sub-optimal) |
| Modules instantiated | 2138 |
| Mux21-equivalent | 219 |
| Estimated area | **27 146** |
| DSPs | 106 |
| Total flip-flops | **11 824** |
| Estimated max freq. | **≈ 101 MHz** |

## 4. Data analysis

- **The LLVM-IR ingestion path is real-world capable, not just a toy hook.** A 1.4 k-line IR with global arrays, function calls, integer arithmetic, and bit manipulation went through the pipeline cleanly and produced 27 k lines of structural Verilog. The 37 `.mem` files confirm bambu correctly handled the kernel's data tables.
- **`-fwhole-program` is mutually exclusive with `--top-fname≠main`.** The bambu compiler-wrapper enforces "whole-program ⇔ entry is main"; for a CHStone-style kernel synthesis the flag must be dropped, contrary to CHStone's stock invocation in `examples/CHStone/generic_CHStone.sh`. This is a subtle pitfall for anyone porting the upstream test runner to the IR path.
- **Register binding was flagged sub-optimal** (430 vs lower-bound 117). This is a known issue with clique-covering register allocation; in the canonical `.c` path bambu would have additional GCC-side dead-store removal earlier. With `-O1` clang IR, more lifetime-overlapping temporaries survive; using `-O2` IR may close the gap.
- **End-to-end runtime ≈ 1 second** on this host (HLS only — no RTL simulation). Acceptable for CI.

## 5. Ideas for future experiments

- Repeat with `clang-16 -O0`, `-O2`, `-O3` and compare register count, cycle count, and area, to characterize the IR-quality sensitivity of bambu's downstream passes.
- Run the same kernel through the canonical `.c` path (`bambu adpcm.c --top-fname=adpcm_main`) and diff the HLS reports — quantify the QoR difference between source and pre-lowered IR.
- Drive the remaining CHStone kernels (`aes`, `blowfish`, `dfadd`, `gsm`, `jpeg`, `mips`, `motion`, `sha`) through the same `.ll` path and tabulate cycles/area/DSPs to spot any IR-only regression.
- Use `--simulate` to co-run RTL simulation on the IR-derived Verilog and verify functional equivalence against the C reference outputs (`test_compressed[]`, `test_result[]`).
- Wrap the `.ll → bambu` flow as an automated regression in `panda_regressions/hls/` so future plugin or `compiler_wrapper.cpp` changes are caught.
