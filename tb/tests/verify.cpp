#include "cpu_testbench.h"
#include <cstdlib>
#include <array>

#define CYCLES 10000

unsigned int ticks = 0;

class IllegalInstrTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/illegal.S";
    }
};

class MisalignedBranchTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/misaligned_branch.S";
    }
};

class FetchOutOfRangeTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/fetch_out_of_range.S";
    }
};

class SingleControlTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/single_control.S";
    }
};

class OfficialAddiBneTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/1_addi_bne.s";
    }
};

class OfficialLiAddTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/2_li_add.s";
    }
};

class OfficialJalRetTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/4_jal_ret.s";
    }
};

class OfficialLbuSbTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/3_lbu_sb.s";
    }
};

class FaultIllegalWordTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/fault_illegal.S";
    }
};

class FaultJalTargetTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/fault_jal.S";
    }
};

class FaultFetchTargetTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/fault_fetch.S";
    }
};

class FaultTriggerWriteTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/fault_trigger_write.S";
    }
};

class FaultReservedReadTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/fault_reserved_read.S";
    }
};

class LoadX0Testbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/load_x0.S";
    }
};

class JalrSameRegTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/jalr_same_reg.S";
    }
};

bool dataMemoryAvailable()
{
    const auto rtl_dir = std::filesystem::path(__FILE__).
        parent_path().parent_path().parent_path() / "rtl";

    return std::filesystem::is_regular_file(rtl_dir / "dmem.sv");
}

#if TB_FULL_RV32I
class Rv32iAluTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/rv32i_alu.S";
    }
};

class Rv32iFlowTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/rv32i_flow.S";
    }
};

class Rv32iMemTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/rv32i_mem.S";
    }
    std::string dataSource() const override
    {
        return "asm/rv32i_mem.mem";
    }
};

class Rv32iFaultTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/rv32i_fault.S";
    }
    std::string dataSource() const override{
        return "asm/rv32i_mem.mem";
    }
};
#endif

TEST_F(CpuTestbench, BaseProgramTest)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    ASSERT_EQ(top->a0, 0);

    // no instructions should retire during reset
    EXPECT_EQ(retireValid(), false);
    EXPECT_EQ(retireWrite(), false);
    EXPECT_EQ(retireRD(), 0);
    EXPECT_EQ(retireValue(), 0);

    top->rst = 0;

    bool reseted = false;
    uint32_t previous = 0;
    bool success = false;

    uint32_t previousPCOffset = 0;
    int retireCount = 0;
    bool sawFallthrough = false;

    constexpr uint32_t expectedPCs[] = {
        0x00, 0x04, 0x08, 0x0C,
        0x10, 0x14, 0x0C};

    for (int i = 0; i < CYCLES; i++)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_EQ(fault(), false) << "Unexpected CPU fault at cycle " << i;

        if (retireValid())
        {
            uint32_t currentPCOffset = retirePC() - 0xBFC00000u;

            if (retireCount < 7)
            {
                EXPECT_EQ(currentPCOffset, expectedPCs[retireCount]);
            }

            if (previousPCOffset == 0x14 && currentPCOffset == 0x18)
            {
                sawFallthrough = true;
            }

            // first retired instruction: addi t1, zero, 255
            if (retireCount == 0){
                EXPECT_EQ(retirePC(), 0xBFC00000u);
                EXPECT_EQ(retireInstr(), 0x0FF00313u);
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 6u);
                EXPECT_EQ(retireValue(), 255u);
            }

            // first BNE: no register writeback
            if (retireCount == 5){
                EXPECT_FALSE(retireWrite());
                EXPECT_EQ(retireRD(), 0u);
                EXPECT_EQ(retireValue(), 0u);
            }

            previousPCOffset = currentPCOffset;
            retireCount++;
        }

        uint32_t current = top->a0;

        if (current == previous)
        {
            continue;
        }

        uint32_t expected = (previous == 254) ? 0 : previous + 1;

        ASSERT_EQ(current, expected) << "Unexpected counter value at cycle " << i;

        if (previous == 254)
        {
            reseted = true;
        }

        if (reseted && previous == 0 && current == 1)
        {
            success = true;
            break;
        }
        previous = current;
    }

    EXPECT_TRUE(sawFallthrough) << "BNE never fell through from 0x14 to 0x18";

    EXPECT_GE(retireCount, 7) << "Fewer than 7 instructions retired";

    if (!success)
    {
        FAIL() << "Counter failed 0 -> 254 -> 0 ->1";
    }
}

TEST_F(IllegalInstrTestbench, IllegalInstruction)
{
    // reset the CPU
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto startPC = symbolPC("_start");
    bool sawStart = false;

    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));

        if (retireValid()){
            ASSERT_FALSE(sawStart);
            EXPECT_EQ(retirePC(), startPC);
            EXPECT_EQ(top->a0, 1u);
            sawStart = true;
        }
    }
    
    ASSERT_TRUE(fault());
    EXPECT_TRUE(sawStart);
    EXPECT_EQ(faultCode(), 3u);
    EXPECT_EQ(faultPC(), 0xBFC00004u);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());
    EXPECT_EQ(top->a0, 1u);

    // cheack that the CPU is still halted
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_TRUE(fault());
    EXPECT_EQ(faultCode(), 3u);
    EXPECT_EQ(faultPC(), 0xBFC00004u);
    EXPECT_EQ(top->a0, 1u);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());

    // verify that reset clears the fault
    top->rst = 1;
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_FALSE(fault());
    EXPECT_EQ(faultCode(), 0u);
    EXPECT_EQ(faultPC(), 0u);
}

TEST_F(MisalignedBranchTestbench, MisalignedBranch)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto startPC = symbolPC("_start");
    bool sawStart = false;

    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));

        if (retireValid()){
            ASSERT_FALSE(sawStart);
            EXPECT_EQ(retirePC(), startPC);
            sawStart = true;
        }
    }

    ASSERT_TRUE(fault());
    EXPECT_TRUE(sawStart);
    EXPECT_EQ(faultCode(), 2u);
    EXPECT_EQ(faultPC(), 0xBFC00004u);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());
    EXPECT_EQ(retireValue(), 0u);
    EXPECT_EQ(top->a0, 0u);

    // check that the CPU is still halted
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_TRUE(fault());
    EXPECT_EQ(faultCode(), 2u);
    EXPECT_EQ(faultPC(), 0xBFC00004u);
    EXPECT_EQ(top->a0, 0u);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());
}

TEST_F(FetchOutOfRangeTestbench, FetchOutOfRange)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto startPC = symbolPC("_start");
    const uint32_t expectedPCs[] = {startPC, startPC + 4u};
    
    unsigned retired = 0;

    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));

        if (retireValid()){
            ASSERT_LT(retired, 2u);
            EXPECT_EQ(retirePC(), expectedPCs[retired]);
            EXPECT_FALSE(fault());
            EXPECT_EQ(faultCode(), 0u);
            EXPECT_EQ(faultPC(), 0u);
            EXPECT_EQ(top->a0, 1u);

            if (retired == 0){
                // ADDI writeback
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 10u);
                EXPECT_EQ(retireValue(), 1u);
            }
            else{
                // BNE has no register writeback
                EXPECT_FALSE(retireWrite());
                EXPECT_EQ(retireRD(), 0u);
                EXPECT_EQ(retireValue(), 0u);
            }

            retired++;
        }
    }

    ASSERT_TRUE(fault());
    EXPECT_EQ(retired, 2u);
    EXPECT_EQ(faultCode(), 1u);
    EXPECT_EQ(faultPC(), 0xBFC01000u);
    EXPECT_EQ(top->a0, 1u);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());

    // cheack that the CPU is still halted
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_TRUE(fault());
    EXPECT_EQ(faultCode(), 1u);
    EXPECT_EQ(faultPC(), 0xBFC01000u);
    EXPECT_EQ(top->a0, 1u);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());
}



TEST_F(SingleControlTestbench, LinkWritesAndReturn)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const uint32_t expectedPCs[] = {
        0xBFC00000u, 0xBFC00004u, 0xBFC00008u, 0xBFC0000Cu,
        0xBFC00014u, 0xBFC00020u, 0xBFC00024u, 0xBFC00018u
    };

    unsigned retired = 0;

    for (int cycle = 0; cycle < CYCLES && retired < 8; cycle++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid()){
            EXPECT_EQ(retirePC(), expectedPCs[retired]);

            // JAL link writeback
            if (retired == 4){
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 1u);
                EXPECT_EQ(retireValue(), 0xBFC00018u);
            }

            // JALR link writeback
            if (retired == 6){
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 5u);
                EXPECT_EQ(retireValue(), 0xBFC00028u);
            }
            retired++;
        }
    }

    ASSERT_EQ(retired, 8u);
    EXPECT_EQ(top->a0, 11u);
    EXPECT_FALSE(retireWrite());
    EXPECT_EQ(retireRD(), 0u);
    EXPECT_EQ(retireValue(), 0u);
}

TEST_F(OfficialAddiBneTestbench, FinalResult)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;
    for (int i = 0; i < CYCLES; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());
    }
    EXPECT_EQ(top->a0, 254u);
}

TEST_F(OfficialLiAddTestbench, FinalResult)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;
    for (int i = 0; i < CYCLES; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());
    }
    EXPECT_EQ(top->a0, 1000u);
}

TEST_F(OfficialJalRetTestbench, FinalResult)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;
    for (int i = 0; i < CYCLES; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());
    }
    EXPECT_EQ(top->a0, 53u);
}

TEST_F(OfficialLbuSbTestbench, ByteStoresAndLoads)
{
    if (!dataMemoryAvailable())
        GTEST_SKIP() << "Waiting for Michael's dmem.sv and shared data bus wiring";

    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const uint32_t expectedData[] = {0x00000064u, 0x0000c800u};
    const unsigned expectedMask[] = {1u, 2u};
    const unsigned expectedReads = TB_ENABLE_CACHE ? 4u : 2u;
    unsigned writes = 0;
    unsigned reads = 0;

    for (int i = 0; i < CYCLES; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (busWriteValid())
        {
            ASSERT_LT(writes, 2u);
            EXPECT_EQ(busWriteAddr(), 0x10000u);
            EXPECT_EQ(busWriteStrb(), expectedMask[writes]);
            EXPECT_EQ(busWriteData(), expectedData[writes]);
            ++writes;
        }
        if (busReadValid()){
            ASSERT_FALSE(busWriteValid());
            ASSERT_EQ(writes, 2u);
            ++reads;
        }
    }

    EXPECT_EQ(writes, 2u);
    EXPECT_EQ(reads, expectedReads);
    EXPECT_EQ(top->a0, 300u);
}

TEST_F(FaultIllegalWordTestbench, LatchesIllegalFault)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;
    const uint32_t site = symbolPC("fault_site");

    // wait for the illegal instruction to reach the fault recording stage
    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        EXPECT_FALSE(retireValid());
    }

    ASSERT_TRUE(fault());
    EXPECT_EQ(faultCode(), 3u);
    EXPECT_EQ(faultPC(), site);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());

    for (int i = 0; i < 4; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        EXPECT_TRUE(fault());
        EXPECT_EQ(faultCode(), 3u);
        EXPECT_EQ(faultPC(), site);
        EXPECT_FALSE(retireValid());
        EXPECT_FALSE(retireWrite());
        EXPECT_FALSE(busReadValid());
        EXPECT_FALSE(busWriteValid());
    }
}

TEST_F(FaultJalTargetTestbench, RejectsMisalignedJump)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;
    const uint32_t site = symbolPC("fault_site");

    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        EXPECT_FALSE(retireValid());
        EXPECT_FALSE(retireWrite());
    }

    ASSERT_TRUE(fault());
    EXPECT_EQ(faultCode(), 2u);
    EXPECT_EQ(faultPC(), site);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());

    for (int i = 0; i < 4; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        EXPECT_TRUE(fault());
        EXPECT_EQ(faultCode(), 2u);
        EXPECT_EQ(faultPC(), site);
        EXPECT_FALSE(retireValid());
        EXPECT_FALSE(retireWrite());
        EXPECT_FALSE(busReadValid());
        EXPECT_FALSE(busWriteValid());
    }
}

TEST_F(FaultFetchTargetTestbench, RejectsOutOfRangeFetch)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto startPC = symbolPC("_start");
    const auto jumpPC = symbolPC("jump_site");

    const uint32_t expectedPCs[] = {startPC, jumpPC};

    unsigned retired = 0;

    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));

        if (retireValid()){
            ASSERT_LT(retired, 2u);
            EXPECT_EQ(retirePC(), expectedPCs[retired]);
            retired++;
        }
    }

    ASSERT_TRUE(fault());
    EXPECT_EQ(retired, 2u);
    EXPECT_EQ(faultCode(), 1u);
    EXPECT_EQ(faultPC(), 0xBFC01000u);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());

    for (int i = 0; i < 4; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        EXPECT_TRUE(fault());
        EXPECT_EQ(faultCode(), 1u);
        EXPECT_EQ(faultPC(), 0xBFC01000u);
        EXPECT_FALSE(retireValid());
        EXPECT_FALSE(retireWrite());
        EXPECT_FALSE(busReadValid());
        EXPECT_FALSE(busWriteValid());
    }
}

TEST_F(FaultTriggerWriteTestbench, RejectsReadOnlyTriggerWrite)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto startPC = symbolPC("_start");
    const uint32_t site = symbolPC("fault_site");
    
    bool sawStart = false;

    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));

        EXPECT_FALSE(busWriteValid());

        if (retireValid()){
            ASSERT_FALSE(sawStart);
            EXPECT_EQ(retirePC(), startPC);
            sawStart = true;
        }
    }

    EXPECT_TRUE(fault());
    EXPECT_TRUE(sawStart);
    EXPECT_EQ(faultCode(), 5u);
    EXPECT_EQ(faultPC(), site);
    EXPECT_FALSE(retireValid());
    EXPECT_FALSE(retireWrite());

    for (int i = 0; i < 4; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        EXPECT_TRUE(fault());
        EXPECT_EQ(faultCode(), 5u);
        EXPECT_EQ(faultPC(), site);
        EXPECT_FALSE(retireValid());
        EXPECT_FALSE(retireWrite());
        EXPECT_FALSE(busReadValid());
        EXPECT_FALSE(busWriteValid());
    }
}

TEST_F(FaultReservedReadTestbench, RejectsReservedAddress)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;
    const uint32_t site = symbolPC("fault_site");

    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));

        EXPECT_FALSE(retireValid());
        EXPECT_FALSE(retireWrite());
        EXPECT_FALSE(busReadValid());
        EXPECT_FALSE(busWriteValid());
    }

    EXPECT_TRUE(fault());
    EXPECT_EQ(faultCode(), 5u);
    EXPECT_EQ(faultPC(), site);
    EXPECT_EQ(top->a0, 0u);

    for (int i = 0; i < 4; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        EXPECT_TRUE(fault());
        EXPECT_EQ(faultCode(), 5u);
        EXPECT_EQ(faultPC(), site);
        EXPECT_FALSE(retireValid());
        EXPECT_FALSE(retireWrite());
        EXPECT_FALSE(busReadValid());
        EXPECT_FALSE(busWriteValid());
    }
}

TEST_F(LoadX0Testbench, PreservesLoadSideEffects)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const uint32_t good = symbolPC("good");
    const uint32_t bad = symbolPC("bad");

    bool good_retired = false;

    for (int i = 0; i < CYCLES && !fault(); i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));

        if (retireValid()){
            ASSERT_FALSE(good_retired);
            EXPECT_EQ(retirePC(), good);
            EXPECT_FALSE(retireWrite());
            good_retired = true;
        }
    }

    EXPECT_TRUE(good_retired);
    ASSERT_TRUE(fault());
    EXPECT_EQ(faultCode(), 5u);
    EXPECT_EQ(faultPC(), bad);
    EXPECT_FALSE(retireValid());
    EXPECT_EQ(top->a0, 0u);
}

TEST_F(JalrSameRegTestbench, UsesOldSourceRegister)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const uint32_t start = symbolPC("_start");
    const uint32_t target = symbolPC("target");
    const uint32_t jump_site = symbolPC("jump_site");

    const uint32_t expected_pc[] = {
        start, jump_site, target
    };

    const uint32_t expected_rd[] = {
        1u, 1u, 10u
    };

    const uint32_t expected_value[] = {
        target, jump_site + 4u, jump_site + 4u
    };

    unsigned retired = 0;

    for (int i = 0; i < CYCLES && retired < 3; i++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid()){
            EXPECT_EQ(retirePC(), expected_pc[retired]);
            EXPECT_TRUE(retireWrite());
            EXPECT_EQ(retireRD(), expected_rd[retired]);
            EXPECT_EQ(retireValue(), expected_value[retired]);

            retired++;
        }
    }

    ASSERT_EQ(retired, 3u);
    EXPECT_EQ(top->a0, jump_site + 4u);
}



// Note this is how we are going to test your CPU. Do not worry about this for
// now, as it requires a lot more instructions to function
// TEST_F(CpuTestbench, Return5Test)
// {
//     system("./compile.sh c/return_5.c");
//     runSimulation(100);
//     EXPECT_EQ(top->a0, 5);
// }

#if TB_FULL_RV32I
TEST_F(Rv32iAluTestbench, StoresAluResults)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto auipcPC = symbolPC("auipc_probe");
    const auto donePC = symbolPC("done");
    const std::array<uint32_t, 21> expected{
        0x80000026u, 0x7FFFFFE4u, 0x00000001u, 0x80000025u,
        0x80000024u, 0x0000000Au, 0x40000002u, 0xC0000002u,
        0x00000001u, 0x00000000u, 0x80000004u, 0x00000001u,
        0x00000001u, 0x7FFFFFFAu, 0xFFFFFFFFu, 0x80000005u,
        0x0000000Au, 0x40000002u, 0xC0000002u, 0xABCDE000u,
        auipcPC - 0x2000u};
    std::size_t storeIndex = 0;
    bool sawDependentWrite = false;
    bool reachedDone = false;

    for (int cycle = 0; cycle < 1000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid() && retireWrite() && retireRD() == 29u)
        {
            EXPECT_EQ(retireValue(), 0x80000027u);
            sawDependentWrite = true;
        }
        if (busWriteValid())
        {
            ASSERT_LT(storeIndex, expected.size());
            EXPECT_EQ(busWriteAddr(), 0x1100u + 4u * storeIndex);
            EXPECT_EQ(busWriteStrb(), 0xFu);
            EXPECT_EQ(busWriteData(), expected[storeIndex]);
            ++storeIndex;
        }

        if (retireValid() && retirePC() == donePC){
            reachedDone = true;
            break;
        }
    }

    EXPECT_TRUE(reachedDone);
    EXPECT_EQ(storeIndex, expected.size()) << "ALU program did not store all 21 results";
    EXPECT_TRUE(sawDependentWrite);
}

TEST_F(Rv32iFlowTestbench, ChecksBranchResults)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto wrongPathPC = symbolPC("wrong_path_store");
    const std::array<uint32_t, 3> expected{0x26u, 0x29u, 0x1Au};
    std::size_t storeIndex = 0;

    const auto jalPC = symbolPC("jal_probe");
    const auto jalrPC = symbolPC("jalr_probe");
    const auto targetPC = symbolPC("jalr_target");
    const auto donePC = symbolPC("done");

    bool sawJal = false;
    bool sawJalr = false;
    bool reachedTarget = false;
    bool reachedDone = false;

    for (int cycle = 0; cycle < 1000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (busWriteValid())
        {
            ASSERT_LT(storeIndex, expected.size());
            EXPECT_EQ(busWriteAddr(), 0x1100u + 4u * storeIndex);
            EXPECT_EQ(busWriteStrb(), 0xFu);
            EXPECT_EQ(busWriteData(), expected[storeIndex]);
            ++storeIndex;
        }

        if (retireValid())
        {
            const auto pc = retirePC();

            if (sawJalr && !reachedTarget){
                ASSERT_EQ(pc, targetPC);
            }

            EXPECT_NE(pc, wrongPathPC) << "Wrong-path store retired";

            if (pc == jalPC)
            {
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 1u);
                EXPECT_EQ(retireValue(), jalPC + 4u);
                sawJal = true;
            }
            else if (pc == jalrPC)
            {
                EXPECT_TRUE(sawJal);
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 5u);
                EXPECT_EQ(retireValue(), jalrPC + 4u);
                sawJalr = true;
            }
            
            else if (pc == targetPC){
                EXPECT_TRUE(sawJalr);
                reachedTarget = true;
            }
            else if (pc == donePC){
                reachedDone = true;
                break;
            }
        }
    }

    EXPECT_EQ(storeIndex, expected.size()) << "flow program did not store all three branch bitmaps";
    EXPECT_TRUE(sawJal) << "jal_probe did not retire";
    EXPECT_TRUE(sawJalr) << "jalr_probe did not retire";
    EXPECT_TRUE(reachedTarget) << "jalr_target did not retire";
    EXPECT_TRUE(reachedDone) << "done did not retire";
}

TEST_F(Rv32iMemTestbench, ChecksMemoryOperations)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto donePC = symbolPC("done");
    const std::array<unsigned, 9> expectedRegisters{
        20u, 21u, 22u, 23u, 24u, 28u, 25u, 26u, 27u
    };
    const std::array<uint32_t, 9> expectedValues{
        0xFFFFFF80u, 0x00000080u, 0xFFFF80FFu, 0x000080FFu,
        0x80FF7F01u, 0x80FF7F02u, 0x80FFCD01u, 0xA5B6CD01u,
        0x11223344u
    };
    const std::array<unsigned, 3> expectedMasks{0x2u, 0xCu, 0xFu};
    const std::array<uint32_t, 3> expectedStoreData{
        0x0000CD00u, 0xA5B60000u, 0x11223344u
    };

    std::size_t writebackIndex = 0;
    std::size_t storeIndex = 0;
    bool reachedDone = false;

    for (int cycle = 0; cycle < 1000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (busWriteValid())
        {
            ASSERT_LT(storeIndex, expectedStoreData.size());
            EXPECT_EQ(busWriteAddr(), 0x10000u);
            EXPECT_EQ(busWriteStrb(), expectedMasks[storeIndex]);
            EXPECT_EQ(busWriteData(), expectedStoreData[storeIndex]);
            ++storeIndex;
        }

        if (retireValid() && retireWrite() &&
            retireRD() >= 20u && retireRD() <= 28u)
        {
            ASSERT_LT(writebackIndex, expectedValues.size());
            EXPECT_EQ(retireRD(), expectedRegisters[writebackIndex]);
            EXPECT_EQ(retireValue(), expectedValues[writebackIndex])
                << "Writeback index " << writebackIndex;
            ++writebackIndex;
        }

        if (retireValid() && retirePC() == donePC)
        {
            reachedDone = true;
            break;
        }
    }

    EXPECT_TRUE(reachedDone) << "Memory program did not reach done";
    EXPECT_EQ(writebackIndex, expectedValues.size());
    EXPECT_EQ(storeIndex, expectedStoreData.size());
}

TEST_F(Rv32iFaultTestbench, StopsOnMisalignedStore)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto badStorePC = symbolPC("bad_store");
    const auto afterBadStorePC = symbolPC("after_bad_store");
    unsigned writes = 0;

    for (int cycle = 0; cycle < 1000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));

        if (retireValid())
        {
            EXPECT_NE(retirePC(), badStorePC);
            EXPECT_NE(retirePC(), afterBadStorePC);
        }

        EXPECT_FALSE(busReadValid());
        if (busWriteValid())
        {
            ++writes;
            ASSERT_EQ(writes, 1u) << "Unexpected second RAM write";
            EXPECT_FALSE(fault());
            EXPECT_EQ(busWriteAddr(), 0x10000u);
            EXPECT_EQ(busWriteStrb(), 0x2u);
            EXPECT_EQ(busWriteData(), 0x0000CD00u);
        }

        if (fault())
        {
            break;
        }
    }

    ASSERT_TRUE(fault()) << "Misaligned store did not fault";
    EXPECT_EQ(faultCode(), 4u);
    EXPECT_EQ(faultPC(), badStorePC);
    EXPECT_EQ(writes, 1u);

    for (int cycle = 0; cycle < 4; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        EXPECT_TRUE(fault());
        EXPECT_EQ(faultCode(), 4u);
        EXPECT_EQ(faultPC(), badStorePC);
        EXPECT_FALSE(retireValid());
        EXPECT_FALSE(busReadValid());
        EXPECT_FALSE(busWriteValid());
    }
}
#endif

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    auto res = RUN_ALL_TESTS();
    return res;
}
