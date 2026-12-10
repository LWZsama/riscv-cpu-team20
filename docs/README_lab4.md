# Lab 4 — Reduced RISC-V CPU

We built a single-cycle CPU that executes `addi` and `bne`. Michael worked on Fetch, Joey on the Datapath, and Lucas on Decode and top-level integration. The top level takes `clk` and `rst` and exposes the register `x10` as `a0`.

## Verification

These commands and results are for the [Lab 4 snapshot (`842f753`)](https://github.com/LWZsama/riscv-cpu-team20/tree/842f753).
Run the commands from the repository root of that checkout. For the current project suite on `main`, see the [testbench guide](../tb/README.md).

```sh
cd tb
./doit.sh
```

All 18 GoogleTest cases across five suites passed with Verilator 5.052. The whole-CPU test, `CpuTestbench.BaseProgramTest`, runs the supplied counter program and checks that `a0` is zero after reset, counts up to 254 without skipping a value, wraps to 0, and reaches 1 again. [Passing GitHub Actions run](https://github.com/LWZsama/riscv-cpu-team20/actions/runs/44186273680)

| Rising edge | `rst` | `a0` |
| :---: | :---: | :---: |
| 1 | 1 | 0 |
| 8 | 0 | 1 |
| 11 | 0 | 2 |
| 764 | 0 | 253 |
| 767 | 0 | 254 |
| 772 | 0 | 0 |
| 775 | 0 | 1 |

## Team challenges

When tests shared one build directory, one suite could accidentally run the model built for another. Each suite now has its own directory under `tb/obj_dir/`. Fetch also depends on a generated ROM image, so the test script now assembles `program.S` before running any suite that needs it.

On Verilator 5.032, the second traced test could abort when the tests shared a simulation context. To resolve that, each test now creates its own Verilator context, model, and waveform trace.

## Design decisions

The active-high reset takes effect on a rising clock edge. It clears the register file and sets the PC to `0xBFC00000`, the program's link address. Fetch subtracts that base to index a byte-addressed ROM, then assembles the instruction in little-endian order. The ROM and register reads are asynchronous.

## Reflection

If we started again, we would run the same test script in CI from a clean checkout as soon as we opened the first integration PR. So that missing build steps in Apple platform can be noticed earlier.
