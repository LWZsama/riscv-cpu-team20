.text
.globl _start

_start:
fault_site:
    # jump to PC + 2, which is not aligned
    # the CPU should report fault code 2 without writing ra
    .word 0x002000EF        # jal ra, +2
