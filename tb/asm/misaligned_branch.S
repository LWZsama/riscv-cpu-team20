.text
.globl _start

_start:
    addi x1, x0, 1
    .word 0x00009163    # bne x1, x0, 2
    addi a0, x0, 7
