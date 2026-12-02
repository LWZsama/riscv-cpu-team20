.text
.globl _start

_start:
fault_site:
    # try to read from a reserved memory address
    # CPU should report fault code 5
    lbu a0, 4(x0)

    # should never be executed
    addi a0, x0, 99
