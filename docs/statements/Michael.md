# Personal Statement

**Yui Yeung (Michael) Chang**

**CID:** 02676878
**GitHub:** `Miguel314pneum`, `Michael-yyc`

## Contributions

- **Single-cycle core.** I extracted the instruction ROM, tested its address handling, and added the data RAM. Lucas and Joey worked on the single-cycle core that used these modules.
  [Instruction ROM](https://github.com/LWZsama/riscv-cpu-team20/commit/b67c9c9) · [Data RAM](https://github.com/LWZsama/riscv-cpu-team20/commit/4159e62)
- **Verification and F1 assembly.** I wrote the testbenches for the F1 starting lights and the supplied PDF reference program and added RV32I instruction tests. For our shared F1 assembly, Lucas wrote the initial program and the pseudo-random delay, Joey contributed to the remaining routines, and I added the trigger polling and delay calls.
  [Verification](https://github.com/LWZsama/riscv-cpu-team20/pull/24) · [F1 assembly](https://github.com/LWZsama/riscv-cpu-team20/commit/3054b74)
- **Pipelined core.** I wrote the memory stage and its testbench, connected the existing load/store unit to the data bus, and added configurable RAM wait cycles and timing tests. Joey wrote the RV32I execute stage, and Lucas implemented the pipeline control and integrated both stages.
  [Pipeline memory stage](https://github.com/LWZsama/riscv-cpu-team20/pull/28)
- **Cache.** I built the interface code between Lucas’s cache controller and the backing RAM. I tested four-word refills, masked writes, consecutive stores, RAM errors, and reset during a transfer. I also adapted the byte-store/load regression for cached and uncached builds. Joey implemented and tested the cache array.
  [Cache interface and tests](https://github.com/LWZsama/riscv-cpu-team20/pull/34)

## Learning and Mistakes

- I learned how to use Git and GitHub to keep track of the team’s progress while we worked on different modules.
- I learned that checking the final value in RAM can miss some bugs. When I sent two identical writes in a row, I counted the completed writes to make sure RAM processed both requests exactly once.
  [Consecutive-store test](https://github.com/LWZsama/riscv-cpu-team20/commit/9ca122b)
- In my first version, a failed RAM read could leave the cache controller waiting indefinitely. I changed the refill logic to stop and report the error, then added a test that deliberately failed one of the reads. That taught me to plan and test how a request ends when it fails.
  [Refill error handling](https://github.com/LWZsama/riscv-cpu-team20/commit/47628ce)

## Special Design Decisions

- I implemented the memory stage to capture a load result in MEM/WB only when RAM signalled completion, so that the same stage could handle immediate and delayed responses over several cycles.
  [Memory stage](https://github.com/LWZsama/riscv-cpu-team20/pull/28)
- If a memory access was misaligned or RAM reported an error, I passed the fault and the instruction’s PC to writeback and prevented the instruction from updating a register.
  [Memory stage](https://github.com/LWZsama/riscv-cpu-team20/pull/28)
- I made the cache interface return a line only after reading all four words successfully. If any read failed, it reported the error so the controller would leave the cache unchanged.
  [Refill error handling](https://github.com/LWZsama/riscv-cpu-team20/commit/47628ce)

## What I Would Do Differently

- I would leave more time to get a larger RV32IM program running on our CPU and compare how it performs with and without the cache. I’d measure total cycles and the number of reads and writes to RAM at different wait settings. I’d also try a program that writes to the same addresses repeatedly to see how much time we spend waiting for write-through stores. That would give me a better idea of where the cache helps and where I’d focus if I wanted to improve it.

## Use of AI

- **Clearer communication.** I asked for advice on naming tests, wording commit messages, editing code comments, and revising this personal statement so my points came across more directly.
- **Debugging.** A few times I spent too long locating errors, so I asked for advice and hints on which areas to look at.
- **Test coverage.** After writing the main tests, I asked AI to suggest additional cases. I also used AI to run some of the tests I had written and check the results.
