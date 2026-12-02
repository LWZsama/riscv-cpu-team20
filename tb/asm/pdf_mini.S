.text
.globl _start

.equ base_pdf, 0x100

_start:
    addi a1, x0, 256        # initialise the loop counter to 256.

init:
    addi a1, a1, -1         # decrement the counter
    sb x0, base_pdf(a1)     # clear the current histogram bin.
    bne a1, x0, init        # repeat until all 256 bins are cleared
    lui a1, 0x10            # input pointer = 0x10000
    addi a2, x0, 0          # number of processed samples = 0
    addi a4, x0, 3          # stop when any bin reaches 3.

    # a1: memory address of the current sample
    # a2: number of processed samples
    # a4: threshold
    # t0: value of the current sample
    # t1: current bin count

build:
    lbu t0, 0(a1)           # read the current sample
    lbu t1, base_pdf(t0)    # read the current bin count
    addi t1, t1, 1          # increment the bin count
    sb t1, base_pdf(t0)     # store the updated bin count

    addi a1, a1, 1          # move to the next sample
    addi a2, a2, 1          # increment the sample count

    bne t1, a4, build       # repeat until a bin reaches 3

    addi a0, a2, 0          # return the number of processed samples

done:
    jal x0, done
