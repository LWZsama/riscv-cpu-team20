.text
.globl _start

_start:
    lui s0, 0x1
    addi s0, s0, 0x100      # result address = 0x1100

    li t0, 0x80000005       # first operand
    li t1, 0x21             # second operand


    # test ADD
    add t2, t0, t1          # expect t2 = 0x80000026
    addi x29, t2, 1         # expect x29 = 0x80000027
    sw t2, 0(s0)            # store the ADD result

    # test SUB
    sub t2, t0, t1          # expect t2 = 0x7FFFFFE4
    sw t2, 4(s0)            # store the SUB result

    # test AND
    and t2, t0, t1          # expect t2 = 0x00000001
    sw t2, 8(s0)            # store the AND result

    # test OR
    or t2, t0, t1           # expect t2 = 0x80000025
    sw t2, 12(s0)           # store the OR result

    # test XOR
    xor t2, t0, t1          # expect t2 = 0x80000024
    sw t2, 16(s0)           # store the XOR result

    # test SLL
    sll t2, t0, t1          # expect t2 = 0x0000000A
    sw t2, 20(s0)           # store the SLL result

    # test SRL
    srl t2, t0, t1          # expect t2 = 0x40000002
    sw t2, 24(s0)           # store the SRL result

    # test SRA
    sra t2, t0, t1          # expect t2 = 0xC0000002
    sw t2, 28(s0)           # store the SRA result

    # test SLT
    slt t2, t0, t1          # expect t2 = 1 (signed comparison)
    sw t2, 32(s0)           # store the SLT result

    # test SLTU
    sltu t2, t0, t1         # expect t2 = 0 (unsigned comparison)
    sw t2, 36(s0)           # store the SLTU result

    # test ADDI
    addi t2, t0, -1         # expect t2 = 0x80000004
    sw t2, 40(s0)           # store the ADDI result

    # test SLTI
    slti t2, t0, -1         # expect t2 = 1 (signed comparison)
    sw t2, 44(s0)           # store the SLTI result

    # test SLTIU
    sltiu t2, t0, -1        # expect t2 = 1 (unsigned comparison)
    sw t2, 48(s0)           # store the SLTIU result

    # test XORI
    xori t2, t0, -1         # expect t2 = 0x7FFFFFFA
    sw t2, 52(s0)           # store the XORI result

    # test ORI
    ori t2, t0, -1          # expect t2 = 0xFFFFFFFF
    sw t2, 56(s0)           # store the ORI result

    # test ANDI
    andi t2, t0, -1         # expect t2 = 0x80000005
    sw t2, 60(s0)           # store the ANDI result

    # test SLLI
    slli t2, t0, 1          # expect t2 = 0x0000000A
    sw t2, 64(s0)           # store the SLLI result

    # test SRLI
    srli t2, t0, 1          # expect t2 = 0x40000002
    sw t2, 68(s0)           # store the SRLI result

    # test SRAI
    srai t2, t0, 1          # expect t2 = 0xC0000002
    sw t2, 72(s0)           # store the SRAI result

    # test LUI
    lui t2, 0xABCDE         # expect t2 = 0xABCDE000
    sw t2, 76(s0)           # store the LUI result

    # test AUIPC
auipc_probe:
    auipc t2, 0xFFFFE       # expect t2 = PC - 0x2000
    sw t2, 80(s0)           # store the AUIPC result

done:
    addi x0, x0, 0          # test complete, no register writeback
    jal x0, done

