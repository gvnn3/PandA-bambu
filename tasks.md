# Tasks — gnn-tryout

Tracking file for tasks executed on the `gnn-tryout` branch. Newest at the top.

## Open / In progress

_(none — all session goals met)_

## Done

- [x] Apply `/knuthramsant` framework to analyze the codebase for LLVM IR → FPGA flow.
- [x] Identify the existing Clang/LLVM frontend integration in bambu and document its entry points
      (`src/Parameter.cpp::FF_LLVM`, `src/wrapper/compiler/compiler_wrapper.cpp::FillTreeManager`,
      `etc/clang_plugin/`, `src/parser/compiler/parse_tree.cpp::ParseTreeFile`).
- [x] Determine the supported LLVM version(s) and required externals
      (Clang 4.0–17.0; macros for {4..13, 16, vvd}; needs `clang`, `clang++`, `llvm-link`,
      `opt`, `llvm-config`, `libclang-N-dev`).
- [x] Install Ubuntu deps via apt: clang-16, libclang-16-dev, llvm-16, llvm-16-dev,
      libboost-all-dev, liblzma-dev, libmpc-dev, libmpfr-dev, libmpfi-dev,
      libglpk-dev, libbdd-dev, autoconf-archive, doxygen, graphviz, verilator.
- [x] Bootstrap autotools (`make -f Makefile.init`) and init submodules
      (`ext/pugixml`, `ext/abseil/abseil-cpp`).
- [x] Configure: `../configure --prefix=/home/gnn/.local/panda --enable-bambu
      --enable-opt --enable-release --with-clang16=/usr/bin/clang-16`.
- [x] Build (`make -j$(nproc)`) and install (`make install`) — bambu binary ~30 MB
      and `libbambu_clang16.a` produced.
- [x] Smoke-test: `clang-16 -emit-llvm -S adder.c` → bambu → `add.v` (230 lines Verilog).
- [x] Initialize `examples/CHStone/CHStone` submodule.
- [x] Real-design smoke-test: `clang-16 -O1 -emit-llvm -S adpcm.c` → bambu (`--top-fname=adpcm_main`)
      → `adpcm_main.v` (27 429 lines, 65 modules, 37 `.mem`, 109 cycles, ~101 MHz, 106 DSPs).
- [x] Record findings in `docs/notebook.md` via `/notebook`.
- [x] Create `gnn-tryout` branch and switch to it.
- [x] Create `prompts.md` and seed with the initial user request.
- [x] Create `tasks.md`.
- [x] Create `docs/notebook.md`.
