.section .text
.globl _start

_start:
    # prepare the address and store value
    lui  x5, 0x10
    addi x6, x0, 0x5A

    sb   x6, 0(x5)
    bne  x6, x0, target

wrong_path_store:
    sb   x0, 0(x5)

wrong_path_addi:
    addi a0, x0, 99

target:
    lbu  a0, 0(x5)

done:
    addi x0, x0, 0
    jal  x0, done
