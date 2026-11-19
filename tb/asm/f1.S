.text
.globl _start
.equ F1_STEP, 16

_start:
    addi a0, x0, 0      # lights off
    addi s0, x0, 0      # light mask = 00000000
    addi s1, x0, 0x5D   # random seed = 93
    jal x0, wait_release

all_on:
    andi t0, s1, 1      # save the lowest bit of s1 into t0
    srli s1, s1, 1      # right shift s1 by 1 bit
    addi t1, x0, 1      # t1 = 1
    bne t0, t1, skip_xor    # skip XOR if lowest bit of old s1 is 0
    addi t1, x0, 0x60   # load 96 into t1
    xor s1, s1, t1

skip_xor:
    # a1: wait time
    andi a1, s1, 7      # only preserve the lower 3 bits of s1, ie 0 <= a1 <=7
    addi a1, a1, 9      # 9 <= a1 <= 16      
    jal x0, final_delay

lights_off:
    addi a0, x0, 0      # a0 = 0
    addi s0, x0, 0      # s0 = 0
    jal x0, wait_release

# TODO: Michael
final_delay:
    jal x0, final_delay

# TODO: Michael
wait_release:
    jal x0, wait_release

# TODO: Michael
wait_press:
    jal x0, wait_press

# TODO: Michael
step_delay:
    jal x0, step_delay

# TODO: Joey
light_next:
    jal x0, light_next

# TODO: Joey
delay:
    jal x0, delay
