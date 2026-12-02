.text
.globl _start

_start:
    lui s0, 0x10            # data base address = 0x10000

    # a valid byte store
    addi t0, x0, 0xCD       # byte to store = 0xCD
    sb t0, 1(s0)            # memory word becomes 0x80FFCD01

    # attempt a misaligned halfword store
    li t0, 0xA5B6           # halfword to store = 0xA5B6

bad_store:
    sh t0, 1(s0)            # address 0x10001 is not 2-byte aligned
                            # expect fault code 4

after_bad_store:
    sw x0, 0(s0)            # attempt to clear the entire word
                            # should never be executed
    