.text
.globl _start

_start:
fault_site:
    # an all-zero instruction is invalid
    # CPU should report fault code 3
    .word 0x00000000

    # should never be executed
    addi a0, x0, 99
