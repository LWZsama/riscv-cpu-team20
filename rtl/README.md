# Team 20 CPU architecture

## RTL and TB Contributions

| RTL file(s)                  | RTL by                      | Testbench file(s)                 | Tests by             |
| ---------------------------- | --------------------------- | --------------------------------- | -------------------- |
| `top.sv`                     | Lucas, Joey, Michael        | `verify.cpp`                      | Lucas, Joey, Michael |
| `cpu_single.sv`              | Lucas, Joey                 | `verify.cpp`                      | Lucas, Joey, Michael |
| `cpu_pipe.sv`                | Lucas                       | `pipe_tb.cpp`                     | Lucas, Joey          |
| `pc.sv`, `branch_unit.sv`    | Lucas                       | `pc_tb.cpp`, `branch_unit_tb.cpp` | Lucas                |
| `decode.sv`, `cpu_types.svh` | Lucas                       | `decode_tb.cpp`                   | Lucas, Joey          |
| `imem.sv`, `dmem.sv`         | Michael                     | `imem_tb.cpp`, `dmem_tb.cpp`      | Michael              |
| `alu.sv`, `datapath.sv`      | Joey                        | `alu_tb.cpp`, `datapath_tb.cpp`   | Joey                 |
| `reg_file.sv`                | Joey                        | `reg_file_tb.cpp`                 | Joey, Lucas          |
| `lsu.sv`                     | Joey, Lucas                 | `lsu_tb.cpp`                      | Joey                 |
| `ex_stage.sv`                | Joey (RV32I), Lucas (RV32M) | `ex_stage_tb.cpp`                 | Joey                 |
| `mem_stage.sv`               | Michael                     | `mem_stage_tb.cpp`                | Michael              |
| `muldiv.sv`                  | Lucas                       | `muldiv_tb.cpp`                   | Lucas                |
| `dcache.sv`                  | Lucas                       | `pipe_tb.cpp`, `verify.cpp`       | Lucas, Michael       |
| `cache_array.sv`             | Joey                        | `cache_array_tb.cpp`              | Joey                 |
| `cache_bus.sv`               | Michael                     | `cache_bus_tb.cpp`                | Michael              |
| Whole CPU                    | See core rows above         | `f1_tb.cpp`, `pdf_tb.cpp`         | Michael              |

## Overview

The default variant of our CPU, `cache-rv32im`, uses a five-stage pipeline, a two-way data cache and
has extra 8 RV32M multiply/divide instructions. The top-level inputs are `clk`, `rst` and `trigger`.
The output `a0` exposes register x10 for the testbench and Vbuddy demos.

```mermaid
flowchart LR
    subgraph TOP["top.sv"]
        ROM["imem.sv"] -->|instruction| CPU["cpu_pipe.sv"]
        CPU -->|fetch address| ROM
        CPU -->|load or store| MAP["Data address decoder"]
        MAP -->|trigger word| TRG["Read-only trigger"]
        MAP -->|mapped data RAM| CACHE["dcache.sv"]
        CACHE -->|refill or write-through| RAM["dmem.sv"]
    end
```

The test scripts select one of five builds with `VARIANT`. Both cores use the same instruction ROM,
data interface and retirement signals.

| Variant        | Core            | What this build does                                                                |
| -------------- | --------------- | ----------------------------------------------------------------------------------- |
| `single`       | `cpu_single.sv` | A single-cycle baseline with 11 instructions needed to run the 5 official programs. |
| `single-rv32i` | `cpu_single.sv` | Extends the baseline to all 37 RV32I instructions used in the projects.             |
| `pipe-rv32i`   | `cpu_pipe.sv`   | Runs the same 37 instructions on the five-stage pipeline.                           |
| `cache-rv32i`  | `cpu_pipe.sv`   | Adds the two-way data cache to the pipeline.                                        |
| `cache-rv32im` | `cpu_pipe.sv`   | Adds the 8 RV32M instructions to the cached pipeline. This is the default variant.  |

<br />

| Variant        | FULL_RV32I | PIPELINED | ENABLE_CACHE | ENABLE_M | RAM_WAIT (default) |
| -------------- | :--------: | :-------: | :----------: | :------: | :----------------: |
| `single`       |     0      |     0     |      0       |    0     |         0          |
| `single-rv32i` |     1      |     0     |      0       |    0     |         0          |
| `pipe-rv32i`   |     1      |     1     |      0       |    0     |         0          |
| `cache-rv32i`  |     1      |     1     |      1       |    0     |         0          |
| `cache-rv32im` |     1      |     1     |      1       |    1     |         0          |

`RAM_WAIT` defaults to 0 for all variants. Set `WAIT=N` when running `tb/doit.sh` or
`tb/official_tests.sh` can override it.

`RAM_WAIT` sets the number of extra clock cycles per backing RAM access. With the default value of
0, our RAM completes each access in the request cycle. Setting `RAM_WAIT` to 2 adds two cycles to
each RAM read or write. A cache read hit avoids this delay by providing the data directly. Changing
`RAM_WAIT` lets us be able to measure whether the cache reduces the total cycle count when backing
memory is slower.

## Interfaces

| Interface             | Signals                                       | How to read them                                                                                                                                                                                                                         |
| --------------------- | --------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Instruction fetch     | `pc`, `instr`, `fetch_err`                    | The core sends a byte address `pc`. The ROM returns a 32-bit instruction `instr` in the same cycle and flags a misaligned(i.e. not a multiple of 4) or out-of-range fetch by raising `fetch_err`.                                        |
| Decode control        | `cpu_types::decode_t`                         | We keep the register numbers, immediate and control signals in one record `cpu_types::decode_t`. The pipeline passes it from decode to execute with the instruction.                                                                     |
| Data access           | CPU side `d_*`, RAM side `ram_*`              | The sender keeps the request unchanged until it is completed (`req && done` at a rising clock edge). The receiver sets `err` if an error occurs. A read hit uses cached data directly, but a read miss need to read four words from RAM. |
| Retirement and faults | `retire_*`, `fault`, `fault_code`, `fault_pc` | `retire_valid` tells if an instruction has finished and `retire_write` tells if it wrote a register. If a fault reaches WB, the core saves its PC and cause, then stops until reset.                                                     |

## Five-stage pipeline

### Stages

| Stage          | Main files                                                                      | Function                                                                                                                                                                                           |
| -------------- | ------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| IF - Fetch     | `pc.sv`, `imem.sv`                                                              | The PC starts at `0xBFC00000`. The ROM reads four consecutive bytes to form a 32-bit instruction in little-endian order.                                                                           |
| ID - Decode    | `decode.sv`, `cpu_types.svh`, `reg_file.sv`                                     | The decoder identifies which registers the instruction reads and writes. The register file provides their values. The hazard logic checks whether the instruction depends on earlier instructions. |
| EX - Execute   | `ex_stage.sv`, `datapath.sv`, `mux.sv`, `alu.sv`, `branch_unit.sv`, `muldiv.sv` | EX uses forwarding to get the latest register values. It selects the ALU inputs, performs calculations, works out memory addresses, and handles branches and jumps.                                |
| MEM - Memory   | `mem_stage.sv`, `lsu.sv`                                                        | MEM handles memory accesses and waits until they complete. For loads, the LSU extracts and extends the required bytes. Results from arithmetic instructions pass directly to WB.                   |
| WB - Writeback | `cpu_pipe.sv`, `reg_file.sv`                                                    | Instructions retire in WB if they are valid and have no fault. Register writes happen on the rising clock edge. The x0 register always reads as zero.                                              |

### Forwarding, stalls and flushes

Suppose the next instruction is `addi x7, x6, 1`. It needs the latest value of `x6`. Whether our
pipeline has to wait depends on which instruction produces that value.

| Instruction immediately before the `addi` | When is `x6` ready?                   | How the `addi` gets it                                      |
| ----------------------------------------- | ------------------------------------- | ----------------------------------------------------------- |
| `add x6, x1, x2`                          | At the end of EX.                     | Forwarded from MEM to EX. No stall is needed.               |
| `lbu x6, 1(x5)`                           | When the memory read finishes in MEM. | The pipeline stalls, then forwards the value from WB to EX. |

Our core decides in EX whether to take a branch. If a branch is taken and MEM is not stalled, the
core updates the PC to the target address and flushes IF and ID. This prevents instructions on the
wrong path from being executed.

### RV32M

We give `muldiv.sv` the same forwarded operands as the ALU. The instruction's `funct3` selects one
of the eight RV32M operations. The unit computes its result in EX. We use `WB_MULDIV` to send it
along the same forwarding and writeback paths as an ALU result.

## Data memory and cache

### Data memory map

`top.sv` decodes the aligned word address from the LSU. The ranges below list the word addresses
on that interface.

| Address | Device |
| --- | --- |
| `0x00000000` | Read-only trigger. A read returns `trigger` in bit 0. A write reports a data access error. |
| `0x00000100`–`0x0001FFFC` | Backing RAM, including the histogram region at `0x00000100`–`0x000001FC`. Requests go through `dcache.sv` in cached variants and straight to `dmem.sv` in the other variants. |
| All other addresses | Unmapped. Accesses report a data access error. |

### Cache hits, refills and replacement

- **`dcache.sv` controls reads and writes.** On a read hit, the cache returns the word straight
  away. We use a write-through cache, so every store goes to RAM. On a successful store hit, we also
  update the selected bytes in the cache. A store miss leaves the cache contents unchanged.

- **`cache_array.sv` stores the data.** Our cache has 128 sets, two ways per set and 16 bytes per
  line. That gives us 4 KiB of data. When we bring in a line, we use a free way first. If both ways
  are in use, one bit per set tells us which way was used least recently and we replace that line.
  This bit is updated after each successful cache hit or line installation.

- **`cache_bus.sv` handles RAM transfers.** On a read miss, we fetch four words at offsets 0, 4, 8
  and 12 from the start of the line. We put the line in the cache once all four reads succeed.

### Cache performance

`CachePerfTestbench.RepeatedLoads` in `tb/tests/pipe_tb.cpp` runs `tb/asm/cache_perf.S`, which reads
the same byte 16 times. Counting from reset release through retirement of `done`, all runs retired
68 instructions and ended with `a0 = 112`.

| Extra RAM wait cycles | `pipe-rv32i` cycles | `cache-rv32i` cycles | Backing RAM reads (off → on) |
| :-------------------: | :-----------------: | :------------------: | :--------------------------: |
|           0           |         118         |         123          |            16 → 4            |
|           2           |         150         |         131          |            16 → 4            |

With the cache on, the first read missed and the next 15 hit. With zero wait cycles, the cached run
took five extra cycles. With two wait cycles per RAM access, we avoided 12 reads and saved 24 wait
cycles. After the five-cycle cost, we **saved 19 cycles overall**.
