.text
.globl _start

_start:
    addi x6, x0, 0xAA           # x6 = 0xAA

fault_site:
    # try to write to the read-only trigger address
    # CPU should report fault code 5
    sb x6, 0(x0)

    # should never be executed
    addi a0, x0, 99
