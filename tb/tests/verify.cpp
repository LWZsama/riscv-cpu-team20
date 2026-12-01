#include "cpu_testbench.h"
#include <cstdlib>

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
        0x10, 0x14, 0x0C
    };

    for (int i = 0; i < CYCLES; i++)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_EQ(fault(), false) << "Unexpected CPU fault at cycle " << i;

        if (retireValid()) {
            uint32_t currentPCOffset = retirePC() - 0xBFC00000u;

            if (retireCount < 7) {
                EXPECT_EQ(currentPCOffset, expectedPCs[retireCount]);
            }
            
            if (previousPCOffset == 0x14 && currentPCOffset == 0x18) {
                sawFallthrough = true;
            }

            previousPCOffset = currentPCOffset;
            retireCount++;
        }

        if (i == 0){
            // first instruction: addi t1, zero, 255
            EXPECT_EQ(retireValid(), true);
            EXPECT_EQ(retirePC(), 0xBFC00000u);
            EXPECT_EQ(retireInstr(), 0x0FF00313u);

            EXPECT_EQ(retireWrite(), true);
            EXPECT_EQ(retireRD(), 6);
            EXPECT_EQ(retireValue(), 255);
        }

        if (i == 5){
            // first BNE: no register writeback
            EXPECT_EQ(retireValid(), true);
            EXPECT_EQ(retireWrite(), false);
            EXPECT_EQ(retireRD(), 0);
            EXPECT_EQ(retireValue(), 0);
        }

        uint32_t current = top->a0;

        if (current == previous){
            continue;
        }

        uint32_t expected = (previous == 254) ? 0 : previous + 1;

        ASSERT_EQ(current, expected) << "Unexpected counter value at cycle " << i;

        if (previous == 254){
            reseted = true;
        }

        if (reseted && previous == 0 && current == 1){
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

    // 1. execute ADDI: a0 = 1
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(top->a0, 1);
    EXPECT_EQ(retireValid(), true);

    // 2. execute the illegal instruction
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(fault(), true);
    EXPECT_EQ(faultCode(), 3);
    EXPECT_EQ(faultPC(), 0xBFC00004u);
    EXPECT_EQ(retireValid(), false);

    // 3. try to execute the following instruction (should not be executed)
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(top->a0, 1);
    EXPECT_EQ(faultPC(), 0xBFC00004u);
    EXPECT_EQ(retireValid(), false);
    EXPECT_EQ(fault(), true);
    EXPECT_EQ(faultCode(), 3);

    // 4. reset CPU again
    top->rst = 1;
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    EXPECT_EQ(fault(), false);
    EXPECT_EQ(faultCode(), 0);
    EXPECT_EQ(faultPC(), 0);
}

TEST_F(MisalignedBranchTestbench, MisalignedBranch)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    // 1. addi x1, x0, 1
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(fault(), false);
    EXPECT_EQ(retireValid(), true);

    // 2. misaligned BNE
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(fault(), true);
    EXPECT_EQ(faultCode(), 2);
    EXPECT_EQ(faultPC(), 0xBFC00004u);
    EXPECT_EQ(retireValid(), false);
    EXPECT_EQ(retireWrite(), false);
    EXPECT_EQ(retireValue(), 0u);

    // 3. fault must remain
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(top->a0, 0);
    EXPECT_EQ(fault(), true);
    EXPECT_EQ(faultCode(), 2);
    EXPECT_EQ(faultPC(), 0xBFC00004u);
    EXPECT_EQ(retireValid(), false);
}

TEST_F(FetchOutOfRangeTestbench, FetchOutOfRange)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    // 1. execute ADDI
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(top->a0, 1);
    EXPECT_EQ(retireValid(), true);
    EXPECT_EQ(retireWrite(), true);
    EXPECT_EQ(fault(), false);
    EXPECT_EQ(faultCode(), 0);
    EXPECT_EQ(faultPC(), 0);

    // 2. execute BNE
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(top->a0, 1);
    EXPECT_EQ(retireValid(), true);
    EXPECT_EQ(retirePC(), 0xBFC00004u);
    EXPECT_EQ(retireWrite(), false);
    EXPECT_EQ(fault(), false);
    EXPECT_EQ(faultCode(), 0);
    EXPECT_EQ(faultPC(), 0);

    // 3. fetch an out-of-range instruction
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(top->a0, 1);
    EXPECT_EQ(retireValid(), false);
    EXPECT_EQ(retireWrite(), false);
    EXPECT_EQ(fault(), true);
    EXPECT_EQ(faultCode(), 1);
    EXPECT_EQ(faultPC(), 0xBFC01000u);

    // 4. verify that the fault remains active
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
    EXPECT_EQ(top->a0, 1);
    EXPECT_EQ(retireValid(), false);
    EXPECT_EQ(retireWrite(), false);
    EXPECT_EQ(fault(), true);
    EXPECT_EQ(faultCode(), 1);
    EXPECT_EQ(faultPC(), 0xBFC01000u);
}



// Note this is how we are going to test your CPU. Do not worry about this for
// now, as it requires a lot more instructions to function
// TEST_F(CpuTestbench, Return5Test)
// {
//     system("./compile.sh c/return_5.c");
//     runSimulation(100);
//     EXPECT_EQ(top->a0, 5);
// }

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    auto res = RUN_ALL_TESTS();
    return res;
}
