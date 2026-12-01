.text
.globl _start

_start:
    # load the first address outside the instruction memory
    lui x5, 0xBFC01         # x5 = 0xBFC01000

jump_site:
    # jump outside the instruction memory and discard the return address
    jalr x0, 0(x5)          # PC = 0xBFC01000

    # should never be executed
    addi a0, x0, 99
