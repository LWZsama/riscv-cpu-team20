.section .text
.globl _start

_start:
    # memory address and loop counter
    lui  x5, 0x10
    addi x6, x0, 16

    # sum = 0
    addi a0, x0, 0

loop:
    # repeatedly load a byte from the same address
    lbu  x7, 0(x5)
    
    # add the loaded value to the sum
    add  a0, a0, x7
    
    # decrement the counter and repeat until zero
    addi x6, x6, -1
    bne  x6, x0, loop

done:
    addi x0, x0, 0
    jal  x0, done
