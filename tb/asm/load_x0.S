.section .text
.globl _start

_start:
good:
    # should read the trigger, retire it normally,
    # and do not write it back
    lbu  x0, 0(x0)
bad:
    # accessing a reserved address triggers Fault 5
    # and no retire
    lbu  x0, 4(x0)

    # should not be executed
    addi a0, x0, 99
