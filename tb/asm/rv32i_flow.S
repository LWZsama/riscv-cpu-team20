.text
.globl _start

_start:
    lui s0, 0x1
    addi s0, s0, 0x100      # result address = 0x1100

    # test case 1: (-1, 0)
    addi t0, x0, -1         # first operand = -1
    addi t1, x0, 0          # second operand = 0
    addi t2, x0, 0          # branch result mask = 0


    # BEQ: -1 != 0, should not jump
    beq t0, t1, beq_taken
    jal x0, beq_done

beq_taken:
    ori t2, t2, 0x01        # set bit 0

beq_done:
    # BNE: -1 != 0, should jump
    bne t0, t1, bne_taken
    jal x0, bne_done

bne_taken:
    ori t2, t2, 0x02        # set bit 1

bne_done:
    # BLT: signed -1 < 0, should jump
    blt t0, t1, blt_taken

wrong_path_store:
    sw x0, 0(s0)            # should never be executed
    jal x0, blt_done

blt_taken:
    ori t2, t2, 0x04        # set bit 2

blt_done:
    # BGE: signed -1 not greater than or equal to 0
    # should not jump
    bge t0, t1, bge_taken
    jal x0, bge_done

bge_taken:
    ori t2, t2, 0x08        # set bit 3

bge_done:
    # BLTU: unsigned 0xFFFFFFFF !< 0, should not jump
    bltu t0, t1, bltu_taken
    jal x0, bltu_done

bltu_taken:
    ori t2, t2, 0x10        # set bit 4

bltu_done:
    # BGEU: unsigned 0xFFFFFFFF > 0, should jump
    bgeu t0, t1, bgeu_taken
    jal x0, bgeu_done

bgeu_taken:
    ori t2, t2, 0x20        # set bit 5

bgeu_done:
    # store the branch result mask
    sw t2, 0(s0)            # expect memory[0x1100] = 0x26



#################################################################

    # test case 2: (-1, -1)
    # t0 is already -1
    addi t1, x0, -1         # second operand = -1, ie. t0 = t1 = -1
    addi t2, x0, 0          # reset the branch result mask


    # BEQ: equal values, should jump
    beq t0, t1, beq_taken_2
    jal x0, beq_done_2

beq_taken_2:
    ori t2, t2, 0x01       # set bit 0

beq_done_2:
    # BNE: equal values, should not jump
    bne t0, t1, bne_taken_2
    jal x0, bne_done_2

bne_taken_2:
    ori t2, t2, 0x02       # set bit 1

bne_done_2:
    # BLT: equal values, should not jump
    blt t0, t1, blt_taken_2
    jal x0, blt_done_2

blt_taken_2:
    ori t2, t2, 0x04       # set bit 2

blt_done_2:
    # BGE: equal values, should jump
    bge t0, t1, bge_taken_2
    jal x0, bge_done_2

bge_taken_2:
    ori t2, t2, 0x08       # set bit 3

bge_done_2:
    # BLTU: equal values, should not jump
    bltu t0, t1, bltu_taken_2
    jal x0, bltu_done_2

bltu_taken_2:
    ori t2, t2, 0x10       # Set bit 4

bltu_done_2:

    # BGEU: equal values, should jump
    bgeu t0, t1, bgeu_taken_2
    jal x0, bgeu_done_2

bgeu_taken_2:
    ori t2, t2, 0x20       # set bit 5

bgeu_done_2:
    # store the second branch result mask
    sw t2, 4(s0)           # expect memory[0x1104] = 0x29



#################################################################

    # test case 3: (0, -1)
    # t1 is already -1
    addi t0, x0, 0          # first operand = 0
    addi t2, x0, 0          # reset the branch result mask


    # BEQ: 0 != -1, should not jump
    beq t0, t1, beq_taken_3
    jal x0, beq_done_3

beq_taken_3:
    ori t2, t2, 0x01        # set bit 0

beq_done_3:
    # BNE: 0 != -1, should jump
    bne t0, t1, bne_taken_3
    jal x0, bne_done_3

bne_taken_3:
    ori t2, t2, 0x02        # set bit 1

bne_done_3:
    # BLT: signed 0 > -1, should not jump
    blt t0, t1, blt_taken_3
    jal x0, blt_done_3

blt_taken_3:
    ori t2, t2, 0x04        # set bit 2

blt_done_3:
    # BGE: signed 0 > -1, should jump
    bge t0, t1, bge_taken_3
    jal x0, bge_done_3

bge_taken_3:
    ori t2, t2, 0x08        # set bit 3

bge_done_3:
    # BLTU: unsigned 0 < 0xFFFFFFFF, should jump
    bltu t0, t1, bltu_taken_3
    jal x0, bltu_done_3

bltu_taken_3:
    ori t2, t2, 0x10        # set bit 4

bltu_done_3:
    # BGEU: unsigned 0 < 0xFFFFFFFF, should not jump
    bgeu t0, t1, bgeu_taken_3
    jal x0, bgeu_done_3

bgeu_taken_3:
    ori t2, t2, 0x20        # set bit 5

bgeu_done_3:
    # store the third branch result mask
    sw t2, 8(s0)            # expect memory[0x1108] = 0x1A




#################################################################

    # test JAL and JALR link writeback

jal_probe:
    jal x1, jalr_probe      # save the address of jalr_target in x1

jalr_target:
    jal x0, done            # skip jalr_probe to avoid another jump

jalr_probe:
    # test bit 0 clearing with an odd target address
    jalr x5, 1(x1)          # jump to (x1 + 1) with bit 0 cleared
                            # save the return address (PC + 4) in x5

done:
    addi x0, x0, 0          # test complete, no register writeback
    jal x0, done

