.text
.globl _start

_start:
    lui s0, 0x10            # data base address = 0x10000

    # test signed and unsigned byte loads
    lb x20, 3(s0)           # sign extend 0x80 to 0xFFFFFF80
    lbu x21, 3(s0)          # zero extend 0x80 to 0x00000080


    # test signed and unsigned halfword loads
    lh x22, 2(s0)           # sign extend 0x80FF to 0xFFFF80FF
    lhu x23, 2(s0)          # zero extend 0x80FF to 0x000080FF


    # test word load and immediate use of the loaded value
    lw x24, 0(s0)           # load the full word 0x80FF7F01
    addi x28, x24, 1        # expect x28 = 0x80FF7F02


    # test byte store and word readback
    addi t0, x0, 0xCD       # byte to store = 0xCD
    sb t0, 1(s0)            # replace the byte at 0x10001
    lw x25, 0(s0)           # expect x25 = 0x80FFCD01


    # test halfword store and word readback
    li t0, 0xA5B6           # halfword to store = 0xA5B6
    sh t0, 2(s0)            # replace the upper two bytes
    lw x26, 0(s0)           # expect x26 = 0xA5B6CD01


    # test word store and word readback
    li t0, 0x11223344       # word to store = 0x11223344
    sw t0, 0(s0)            # replace all four bytes
    lw x27, 0(s0)           # expect x27 = 0x11223344

done:
    addi x0, x0, 0          # test complete, no register writeback
    jal x0, done

