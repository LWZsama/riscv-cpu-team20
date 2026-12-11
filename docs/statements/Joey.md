# Personal statement — Joey (Zeyu) Liu

## Contributions

- **Single-cycle datapath and F1:** I worked on the ALU, datapath and register file, and added unit tests for them. My part of the F1 program was the `light_next` and `delay` routines. Michael Chang added trigger polling and the calls to the delay routine, and Lucas Luo wrote the initial F1 program. [Datapath and unit tests](https://github.com/LWZsama/riscv-cpu-team20/commit/0a6650b) · [F1 routines](https://github.com/LWZsama/riscv-cpu-team20/commit/2ab636f)
- **Load/store unit and CPU tests:** I added the load/store unit (LSU) and tests for byte, halfword and word accesses, plus decode and CPU tests. The LSU handles sign extension, byte masks and alignment. Lucas shared the LSU work and separated request generation from load data extraction. Michael implemented the backing RAM. [LSU and tests](https://github.com/LWZsama/riscv-cpu-team20/commit/39818a6) · [Lucas’s LSU change](https://github.com/LWZsama/riscv-cpu-team20/commit/492e5dd)
- **Pipeline execute stage:** I worked on the RV32I execute stage and its tests. A newer pending load blocks forwarding an older value for the same register. The load-use test checks that the next instruction gets the loaded value and writes back `128`. Lucas wired the stage into the CPU and moved that test into the shared pipeline testbench. [Execute stage](https://github.com/LWZsama/riscv-cpu-team20/commit/1991b5f) · [Load-use test](https://github.com/LWZsama/riscv-cpu-team20/commit/750450c) · [Lucas’s integration](https://github.com/LWZsama/riscv-cpu-team20/commit/5b5d515)
- **Cache array:** I worked on the two-way cache array and its unit tests. The array fills an empty way first and uses one replacement bit per set when both ways are full. I checked that touching the first of two lines keeps it in the cache when a third is installed. Lucas wrote the cache controller, and Michael wrote the RAM interface. [Cache array](https://github.com/LWZsama/riscv-cpu-team20/commit/c850701) · [Array tests](https://github.com/LWZsama/riscv-cpu-team20/commit/b01b199)

## Reflection

The first version of the F1 delay loop assumed the counter started above zero. With a zero delay, it still entered the loop and decremented past zero instead of returning immediately. The revised routine checks for zero before decrementing `a1`. That taught me to check the smallest inputs first. Next time I would test delays of zero and one before running the full light sequence. With more time, I would also test longer sequences of cache reads and partial writes against a simple reference model. [Delay fix](https://github.com/LWZsama/riscv-cpu-team20/commit/8ed77e9)

## How I used AI

I used AI at a few points during the project. Early on, at the beginning of the project, I used it to help me learn RISC-V instructions in order to write the F1 assembly, and how the datapath connects to the rest of the CPU. And I used it to get more familiar with writing c++ testbenches in GoogleTest style. It helped me draft some early test cases and debug some test failures.
