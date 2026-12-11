# Tests and Vbuddy demos

## RTL and TB Contributions

See [here](../docs/RTL.md#rtl-and-tb-contributions).

## Running the tests

From the repository root, run the full test suite with:

```sh
./tb/doit.sh
```

By default, this runs all the testbenches in `tb/tests/` with `VARIANT=cache-rv32im` and `WAIT=0`.
You can change three things:

| Option          | What it does                                                                                           |
| --------------- | ------------------------------------------------------------------------------------------------------ |
| `VARIANT`       | Selects the CPU build. Choose `single`, `single-rv32i`, `pipe-rv32i`, `cache-rv32i` or `cache-rv32im`. |
| `WAIT`          | Sets the number of extra cycles for each backing RAM access. See [here](../rtl/README.md#overview).    |
| Testbench paths | To run only certain testbenches, list their `.cpp` paths after `./tb/doit.sh`, separated by spaces.    |

```sh
# run only the data memory tests with the default settings
./tb/doit.sh tb/tests/dmem_tb.cpp

# run the data memory and pipeline tests with a two-cycle RAM wait on the cache-rv32i variant
VARIANT=cache-rv32i WAIT=2 ./tb/doit.sh tb/tests/dmem_tb.cpp tb/tests/pipe_tb.cpp
```

### Reproducing the cache performance results

Run the pipeline testbench with the cache off (`pipe-rv32i`) and on (`cache-rv32i`) at each RAM wait
setting. `CachePerfTestbench.RepeatedLoads` prints the cycle count, retired instructions, backing
RAM accesses, and cache hits and misses. Compare the output with the
[cache performance table](../rtl/README.md#cache-performance).

```sh
VARIANT=pipe-rv32i WAIT=0 ./tb/doit.sh tb/tests/pipe_tb.cpp
VARIANT=cache-rv32i WAIT=0 ./tb/doit.sh tb/tests/pipe_tb.cpp
VARIANT=pipe-rv32i WAIT=2 ./tb/doit.sh tb/tests/pipe_tb.cpp
VARIANT=cache-rv32i WAIT=2 ./tb/doit.sh tb/tests/pipe_tb.cpp
```

## Official test programs

```sh
./tb/official_tests.sh
```

This runs the five official assembly programs provided in `tb/asm` on the selected CPU. For each
program, the script prints the expected value of register `a0` and the value the CPU actually
produced.

| Program        | Expected `a0` | Measured `a0` |
| -------------- | ------------: | ------------: |
| `1_addi_bne.s` |           254 |           254 |
| `2_li_add.s`   |          1000 |          1000 |
| `3_lbu_sb.s`   |           300 |           300 |
| `4_jal_ret.s`  |            53 |            53 |
| `5_pdf.s`      |         15363 |         15363 |

All five programs gave these results on all five variants with `WAIT=0`. The results for each
variant are in [`tb/official_test_results.txt`](../tb/official_test_results.txt).

## F1 starting lights

For either Vbuddy demo, plug in the Vbuddy and put its serial port path on the first line of
`tb/tests/vbuddy/vbuddy.cfg`.

```sh
./tb/f1_vbuddy.sh
```

The script assembles `tb/asm/f1.S` and runs it on the CPU. When the terminal asks you to press the
Vbuddy knob, press it once. The eight LEDs light up one at a time. Once all eight are on, they stay
lit for a short delay and then go out together.

Each bit in the low byte of `a0` controls one LED. The program sets one more bit at each step. The
testbench sends the new value to the LED bar whenever `a0` changes.

The recording is also saved in [`assets/f1_vbuddy.mp4`](../assets/f1_vbuddy.mp4).

<https://github.com/user-attachments/assets/0c748792-e3c7-43b9-9e70-2aa4648d0765>

## Reference PDF program

```sh
./tb/pdf_vbuddy.sh
```

The CPU runs `tb/reference/pdf.s` with samples from `tb/reference/gaussian.mem`. The program counts
how often each byte value occurs and stops counting when one value has appeared 200 times. It then
sends 255 counts through `a0`. The Vbuddy screen shows a dotted, roughly bell-shaped curve. The
horizontal axis is the byte value and the height shows how often it occurred.

The automated test in `tb/tests/pdf_tb.cpp` counts the same samples independently and checks each of
the 255 values that the CPU produces.

<p align="center">
  <img src="../assets/pdf_vbuddy.jpg" alt="Gaussian histogram on the Vbuddy" width="500">
</p>

## Testbenches

The files below are in `tb/tests/`. The first four run programs on the whole CPU. The others test
individual modules.

| Testbench            | What we test                                                                                                               | Example from the tests                                                                                                                                                          |
| -------------------- | -------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `verify.cpp`         | We run the first four official programs on the whole CPU. Other cases check jumps, register writes and faults.             | The third official program stores 100 and 200 in neighbouring bytes, reads them back and adds them. The test expects `a0 = 300`.                                                |
| `pdf_tb.cpp`         | We check a small histogram and the final count from the fifth official program.                                            | For the reference PDF program, the testbench counts the Gaussian samples independently and compares all 255 values that the CPU sends to `a0`.                                  |
| `f1_tb.cpp`          | We check the lights at startup, run two F1 sequences and reset the CPU partway through another run.                        | The test follows the light pattern in `a0` and counts the delay-loop iterations while all eight lights are on. It expects 15 in the first run and 16 in the second.             |
| `pipe_tb.cpp`        | We run short programs that check branch flushing, load-use stalls and cache performance.                                   | In `pipe_load_use.S`, a load returns 127 and the very next instruction adds one. That instruction must write 128 to `x7`.                                                       |
| `pc_tb.cpp`          | We check when the PC resets, takes a new address or holds the old one.                                                     | With the enable low, changing the proposed address from `0xBFC00004` to `0xBFC00008` must leave the PC at `0xBFC00004`.                                                         |
| `imem_tb.cpp`        | We fill the instruction ROM with known bytes and read the first two instructions and the last valid word.                  | The last four bytes must read back as `0x12345678`. A fetch beyond the ROM or at an unaligned address must raise an error.                                                      |
| `decode_tb.cpp`      | We check the immediate, register numbers and control signals that the decoder produces for each supported instruction set. | The same eight RV32M encodings must decode as valid with the M extension enabled and as illegal with it disabled.                                                               |
| `reg_file_tb.cpp`    | We write values into the register file, read them through both ports and check the effects of reset.                       | A write to `x0` must leave it at zero. A write to `x10` must appear on the `a0` output.                                                                                         |
| `mux_tb.cpp`         | We set the two inputs to different values and try both settings of the select signal.                                      | With select at 0, the output must follow input 0. With select at 1, it must follow input 1.                                                                                     |
| `alu_tb.cpp`         | We check addition, subtraction, bitwise operations, shifts and comparisons.                                                | For example, `0xFFFFFFFF` represents −1 in a signed comparison, so it is less than 1. With the same bits treated as unsigned, it is greater than 1.                             |
| `datapath_tb.cpp`    | We check which inputs reach the ALU and which result the datapath selects for writeback.                                   | For `auipc`, we give the PC and the registers different values and check that writeback gets the PC plus the upper immediate.                                                   |
| `branch_unit_tb.cpp` | We check whether each branch is taken and what address the CPU should fetch next.                                          | For `bne` with equal operands, the next address must be `PC + 4`, even when the unused branch target would be misaligned.                                                       |
| `ex_stage_tb.cpp`    | We check operand forwarding, load-use detection and jump targets in the execute stage.                                     | When two older instructions have written or will write the same register, EX must use the newer value. A pending load must also block forwarding an older value from writeback. |
| `muldiv_tb.cpp`      | We check the eight multiply, divide and remainder instructions with signed and unsigned inputs.                            | For division of 37 by zero, the expected quotient is `0xFFFFFFFF` and the expected remainder is 37.                                                                             |
| `lsu_tb.cpp`         | We check how the load/store unit picks bytes from a word, extends a load and reports misaligned accesses.                  | For a byte store at `0x10001`, the bus address must be `0x10000` and the byte mask must be `0010`.                                                                              |
| `mem_stage_tb.cpp`   | We check how the memory stage passes results to writeback, waits for a load and reports memory faults.                     | While RAM is busy, the load must keep writeback invalid. Once RAM returns `0x11223344`, writeback must receive that word on the next rising edge.                               |
| `dmem_tb.cpp`        | We read the initial RAM contents, write individual byte lanes and make repeated requests.                                  | With a nonzero RAM wait, we also reset the module during a pending write and read the word back to check that it kept its old value.                                            |
| `cache_array_tb.cpp` | We check word selection, byte updates, reset and replacement in the two-way cache.                                         | One test fills both ways, then asserts `touch_i` after a read hit on the first line to mark it as recently used. Installing a third line in the same set evicts the second.     |
| `cache_bus_tb.cpp`   | We check cache-line refills and write-through stores against a RAM that can delay a reply or return an error.              | For a refill starting at `0x10000`, the bus must read four words in order and keep each address steady until RAM accepts the read.                                              |
