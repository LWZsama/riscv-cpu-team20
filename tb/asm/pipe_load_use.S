.section .text
.globl _start

_start:
    lui  x5, 0x10

load_byte:
    lbu  x6, 1(x5)
consume_byte:
    addi x7, x6, 1
store_byte:
    sb   x7, 2(x5)
read_back:
    lbu  a0, 2(x5)

done:
    addi x0, x0, 0
    jal  x0, done
