.text
.globl _start

_start:
    addi t0, x0, 1          # t0 = 1
    addi a0, x0, 7          # a0 = 7
    
    # test a branch that should not be taken
    bne t0, t0, fail        # do not jump to fail

    # test a branch that should be taken
    bne t0, x0, call_site   # jump to call_site
    addi a0, x0, 99         # should be skipped

call_site:
    jal ra, sub             # ra = address of done, and jump to sub

done:
    addi x0, x0, 0          # test complete, a0 should be 11
    jal x0, done            # infinite loop

sub:
    addi a0, a0, 4          # a0 = a0 + 4, ie. 11

return_site:
    jalr x5, 1(ra)          # jump to (ra + 1) with bit 0 cleared
                            # x5 = PC + 4

fail:
    # this should never be executed
    addi a0, x0, 99         # a0 = 99, to identify failure
    jal x0, done
