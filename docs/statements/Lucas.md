# Personal Statement

- Name: Wenze(Lucas) Luo
- CID: 02648513
- Github: [LWZsama](https://github.com/LWZsama)
- E-mail: lucas.luo25@imperial.ac.uk

I worked on decode, CPU control, system integration and verification. My main job was getting
modules written by three people to behave as one CPU.

## My contributions

- **Control and pipeline.** I wrote the PC and branch logic, defined shared controls in
  `cpu_types.svh`, and extended the decoder to our 37 RV32I instructions. I moved the single-cycle
  core out of `top.sv` and implemented stalls, flushes, writeback, retirement and fault handling in
  `cpu_pipe.sv`. I connected Joey’s execute stage and Michael’s memory stage. We kept the
  single-cycle build so we could run the same programs on both cores.
  [Decoder](https://github.com/LWZsama/riscv-cpu-team20/commit/9a78f747672d5bf99c4b388cd7e24121bc03c1b8),
  [Core extraction](https://github.com/LWZsama/riscv-cpu-team20/commit/823f4fd8f04baa4d8197a7a7c834d4f758cc6aec),
  [Pipeline integration](https://github.com/LWZsama/riscv-cpu-team20/commit/5b5d51567dc1553945a81e77fbe9037669cd94ba)

- **Cache and RV32M.** I wrote the write-through controller that connects Joey’s cache array to
  Michael’s cache bus. I integrated the cache into top.sv, added hit and miss counters, and wrote a
  performance test to compare cached and uncached execution. I also implemented all eight RV32M
  instructions in a combinational unit and connected it to the existing forwarding and writeback
  paths.
  [Cache and test](https://github.com/LWZsama/riscv-cpu-team20/commit/1d7be0601925a7e79bf866283a2d9954e7135aed),
  [RV32M](https://github.com/LWZsama/riscv-cpu-team20/commit/d7d717c6c7c2eac550efc5521c355eb688ac81e5)

- **Programs and tools.** I wrote the initial F1 assembly, including the pseudo-random delay after
  all eight lights come on. Joey and Michael completed the other routines. I worked on the F1 and
  Gaussian histogram Vbuddy demos and added a runner script that reports the actual final `a0` for
  each official program.
  [F1 assembly](https://github.com/LWZsama/riscv-cpu-team20/commit/b8af421aa906b9c0726400c9033cdc61470caa28),
  [F1 demo](https://github.com/LWZsama/riscv-cpu-team20/commit/8995b704fa187a0fd94a0e2fd512fe21dfc3c698),
  [PDF demo](https://github.com/LWZsama/riscv-cpu-team20/commit/8d4c6ce4b24d2cd3197d40f501abdc6a2cc7f075),
  [Official test runner](https://github.com/LWZsama/riscv-cpu-team20/commit/a89f20d6bf0cdaaf9aed9b45ad30c56beb04cec7)

- **Verification.** I added tests for instruction retirement, register writes, memory access order
  and fault handling. I also tested whether branch flushing prevents wrong-path stores from reaching
  RAM. These checks helped us verify internal CPU behaviour rather than relying only on the final
  value of `a0`.
  [Memory access and retirement tests](https://github.com/LWZsama/riscv-cpu-team20/commit/a2c67abc80d953673a13af5fffe30bf816f11e80),
  [Branch flushing test](https://github.com/LWZsama/riscv-cpu-team20/commit/b932885d8aeac84b4473cffd58693396ad3b3b49)

- **Development infrastructure.** I set up GitHub Actions CI during Lab 4 and improved our build
  scripts to support five CPU variants and configurable RAM wait cycles. I also used AI to help
  develop a SystemVerilog formatter and IntelliSense configuration for VS Code.
  [CI](https://github.com/LWZsama/riscv-cpu-team20/commit/ca24701),
  [Build configurations](https://github.com/LWZsama/riscv-cpu-team20/commit/ffe666a)

## Design decisions

I chose to extract the single-cycle logic from top and keep it in a standalone .sv file core rather
than replace it with the pipelined core. This gave us a working baseline for debugging and allowed
us to compare the effect of pipelining, caching and RV32M using the same programs and tests.

For RV32M, I chose a combinational multiplication and division unit rather than a multi-cycle
design. This allowed me to reuse the existing forwarding and writeback paths without adding extra
pipeline control or stalls. Since our project focused on simulation, I prioritised simplicity.
However, in real hardware, this design could increase the critical path and limit the maximum clock
frequency, so if I had more time, I would also try to improve this.
[Core extraction](https://github.com/LWZsama/riscv-cpu-team20/commit/823f4fd8f04baa4d8197a7a7c834d4f758cc6aec),
[RV32M](https://github.com/LWZsama/riscv-cpu-team20/commit/d7d717c6c7c2eac550efc5521c355eb688ac81e5)

## What I learned

When I first connected the cache, I mixed up what "done" meant on the CPU and RAM buses. One RAM
reply completes one word of a four-word refill. A CPU read hit can finish with no RAM reply at all.
I also used the CPU write-enable signal when recording a backing RAM write. I changed the monitor to
take its enable, address, byte mask and data from the RAM side. I would now define exactly what
counts as a completed transfer on each interface before connecting them.
[Cache integration](https://github.com/LWZsama/riscv-cpu-team20/commit/1d7be0601925a7e79bf866283a2d9954e7135aed)

In Joey’s LSU, one `always_comb` block both prepared the memory request and selected the loaded byte
from the response. Verilator reported a circular dependency during integration. I split the block so
the address and byte enables could be calculated independently of the returned word. This helped me
understand how the way I group SystemVerilog assignments affects the dependencies the tool sees.
[LSU fix](https://github.com/LWZsama/riscv-cpu-team20/commit/492e5dd7a8a2753d7d42f7eb0c915561a94d90b6)

Testing RV32M also made me read the RISC-V specification more carefully, for example, its rules for
division by zero and signed overflow. As a team, we built up regression tests from the start.
Agreeing on interfaces, reviewing each other’s GitHub PRs and running those tests before merging
helped me get better at working across branches.
[RV32M tests](https://github.com/LWZsama/riscv-cpu-team20/commit/d7d717c6c7c2eac550efc5521c355eb688ac81e5)

Reviewing my teammates’ code taught me what to explain when I ask someone to review mine. A useful
GitHub pull request tells the reviewer what changed, who else it affects and which test shows it
works(although we didn't quite achieve that). Our short meetings also taught me to ask early when a
change might affect someone else’s module. Git tags gave us a simple way to keep track of our
progress. We could name the exact CPU version we had tested when we compared results.

## What I would do differently

I would refactor `decode.sv`. Many ALU instructions repeat the same register-use and writeback
settings. Grouping those settings would make their differences easier to see.

With more time, I would cross-compile a larger open-source program for RV32IM, adapt its startup
code and I/O, and get it running on our CPU. That would give me a useful workload for trying branch
prediction and measuring how many pipeline flushes it saves. After that I would explore a two-issue
superscalar core, starting with pairs of independent instructions. I would check its output against
a reference simulator and use synthesis to compare hardware cost and clock speed, including the
trade-off between our current divider and a multi-cycle one.

I left too much of my work until close to the deadline. By then I felt under pressure to finish
everything at once, and there was little time left to try new ideas. With three of us sharing the
work, I would agree on an earlier date with my teammates for getting each CPU version running
together. I could then plan my own tasks around that date and leave a few days to fix problems or
try an extension without the same last-minute pressure.

## How I used AI

I wrote my RTL, but sometimes used AI to debug SystemVerilog syntax errors, which became easier to
fix myself with practice. Also, I wrote my C++ module tests but used AI to suggest edge cases. I
also sometimes used it to help review larger PRs.

As for generated contents, AI helped me write `.github/workflows/ci.yml` and generated the
SystemVerilog formatter, `.vscode/format-systemverilog.el`. I relied heavily on AI for
`tb/configure_intellisense.py` and also changed it myself. The script fixed misleading VS Code
errors by matching each testbench to its generated Verilator headers. I used AI to improve `doit.sh`
and `compile.sh` while learning shell syntax. I later moved the variant selection from `doit.sh`
into `variant.sh`.

AI suggested making internal RTL signals visible to our C++ tests. Therefore, I exposed signals such
as retire_valid through Verilator and added helper functions to our shared testbench. We used them
regularly to check when an instruction finished and, if it wrote to a register, which register it
updated and what value it wrote.

For our project documentation and this personal statement, I used AI to make my English read more
naturally and to express technical details more precisely. I also used the built-in Copilot features
in VS Code and GitHub to generate my commit messages and pull request titles.
