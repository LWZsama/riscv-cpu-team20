#include "base_testbench.h"

class FetchTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 0;
        top->pc_src = 0;
        top->imm_op = 0;
    }
    void clockCycle(int cycles = 1)
    {
        for (int i = 0; i < cycles; i++)
        {
            top->clk = 0;
            top->eval();

            top->clk = 1;
            top->eval();

            top->clk = 0;
            top->eval();
        }
    }
    void SetUp() override
    {
        top = std::make_unique<Vdut>();
        initializeInputs();
    }

    void TearDown() override
    {
        top->final();
    }
};

TEST_F(FetchTestbench, Reset)
{
    top->rst = 1;
    clockCycle();
    EXPECT_EQ(top->pc, 0xBFC00000u);
    EXPECT_EQ(top->instr, 0x0FF00313u);
}

TEST_F(FetchTestbench, SequentialPC)
{
    top->rst = 1;
    clockCycle();
    top->rst = 0;
    clockCycle();
    EXPECT_EQ(top->pc, 0xBFC00004u);
    clockCycle();
    EXPECT_EQ(top->pc, 0xBFC00008u);
}

TEST_F(FetchTestbench, TakenBackwardBranch)
{
    top->rst = 1;
    clockCycle();
    top->rst = 0;
    clockCycle(5);
    EXPECT_EQ(top->pc, 0xBFC00014u);
    top->pc_src = 1;
    top->imm_op = 0xFFFFFFF8u;
    clockCycle();
    EXPECT_EQ(top->pc, 0xBFC0000Cu);
}

TEST_F(FetchTestbench, BranchNotTaken)
{
    top->rst = 1;
    clockCycle();
    top->rst = 0;
    clockCycle(5);
    top->pc_src = 0;
    top->imm_op = 0xFFFFFFF8u;
    clockCycle();
    EXPECT_EQ(top->pc, 0xBFC00018u);
}

TEST_F(FetchTestbench, ResetPriority)
{
    top->rst = 1;
    clockCycle();
    top->rst = 0;
    clockCycle(3);
    top->pc_src = 1;
    top->imm_op = 0xFFFFFFF8u;
    top->rst = 1;
    clockCycle();
    EXPECT_EQ(top->pc, 0xBFC00000u);
}

TEST_F(FetchTestbench, SynchronousReset)
{
    top->rst = 1;
    clockCycle();
    top->rst = 0;
    clockCycle(2);
    top->rst = 1;
    top->eval();
    EXPECT_EQ(top->pc, 0xBFC00008u);
    clockCycle();
    EXPECT_EQ(top->pc, 0xBFC00000u);
}

TEST_F(FetchTestbench, InstructionRead)
{
    top->rst = 1;
    clockCycle();
    EXPECT_EQ(top->instr, 0x0FF00313u);
    top->rst = 0;
    top->clk = 0;
    top->eval();
    top->clk = 1;
    top->eval();
    EXPECT_EQ(top->pc, 0xBFC00004u);
    EXPECT_EQ(top->instr, 0x00000513u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}