.section .text
.globl _start

_start:
    jal  ra, jump_site

target:
    addi a0, ra, 0
    jal  x0, done

jump_site:
    # jump using the old value of ra before writing PC + 4 to ra
    # check that JALR works correctly when rd == rs1
    jalr ra, 0(ra)

done:
    addi x0, x0, 0
    jal  x0, done
