# Team 20 RISC-V CPU

## Content Table

| Topic                | Files                                                                                                       |
| -------------------- | ----------------------------------------------------------------------------------------------------------- |
| Design               | [rtl/README.md](rtl/README.md)                                                                            |
| Verification         | [tb/README.md](tb/README.md)                                                                              |
| Evidences            | [F1](assets/f1_vbuddy.mp4), [PDF](assets/pdf_vbuddy.jpg), [5 assembly programs](tb/official_test_results.txt) |
| Personal Statements  | [Lucas](docs/statements/Lucas.md), [Joey](docs/statements/Joey.md), [Michael](docs/statements/Michael.md)   |
| AI Usage Declaration | [docs/AI_USAGE.md](docs/AI_USAGE.md)                                                                      |

## Team members

| Name                     | CID      | GitHub username                                                                                       | E-mail                           |
| ------------------------ | -------- | ----------------------------------------------------------------------------------------------------- | -------------------------------- |
| Wenze(Lucas) Luo         | 02648513 | [LWZsama](https://github.com/LWZsama)                                                                 | <lucas.luo25@imperial.ac.uk>     |
| Zeyu(Joey) Liu           | 02590274 | [millennialstookallthenames](https://github.com/millennialstookallthenames)                           | <zeyu.liu24@imperial.ac.uk>      |
| Yui Yeung(Michael) Chang | 02676878 | [Miguel314pneum](https://github.com/Miguel314pneum) and [Michael-yyc](https://github.com/Michael-yyc) | <michael.chang25@imperial.ac.uk> |

## What we built

We built a RISC-V CPU that supports 37 RV32I instructions and all 8 RV32M instructions, with a
5-stage pipeline, hazard handling and a 4 KiB two-way set-associative data cache.

Starting with a single-cycle core that can run the five official assembly programs. We extended it
to 37 RV32I instructions, then built a 5-stage pipeline. The pipeline forwards results between
stages and stalls when the next instruction needs a load that is still waiting for memory. Our final
CPU variant, `cache-rv32im`, adds a 2-way data cache and the eight RV32M instructions.

All five CPU variants passed all five official programs with `WAIT=0`. We also ran our F1 starting
lights program and the supplied histogram program on the CPU in Verilator. The Vbuddy shows the F1
sequence on its LEDs and the distribution of the Gaussian samples on its screen.

## How we worked

Before each stage, we held a short meeting to agree on who would build each module and each test,
which signals the modules would share and how they should behave. This helped us work on our own
branches and connect the modules later. We merged our changes into `main` through pull requests.
GitHub Actions ran our regression tests on every branch push and on pull requests to `main` or
`lab4`, so we could see early if a change broke something that used to work. We tagged our CPU
releases as we completed each stage, from `v1.0.0` to `v5.0.0`.

## Prerequisites

To build and run the tests, install Verilator, a C++17 compiler, Make, GoogleTest, and the RISC-V
GNU binutils (`riscv64-unknown-elf-*`). The test script uses `pkg-config` to find GoogleTest. If
needed, set `GTEST_CFLAGS` and `GTEST_LIBS` directly. See the
[CI workflow](.github/workflows/ci.yml) for an example setup.

## Quick start

Run these commands from the repository root.

| To run                                                       | Command                  |
| ------------------------------------------------------------ | ------------------------ |
| The five official programs and print their final `a0` values | `./tb/official_tests.sh` |
| All automated tests                                          | `./tb/doit.sh`           |
| F1 starting lights on Vbuddy                                 | `./tb/f1_vbuddy.sh`      |
| The Gaussian histogram on Vbuddy                             | `./tb/pdf_vbuddy.sh`     |

For more infomation, please go to [`tb/README.md`](tb/README.md).
