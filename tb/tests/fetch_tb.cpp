#include "base_testbench.h"

class FetchTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->clk_i = 0;
        top->rst_i = 0;
        top->pc_src_i = 0;
        top->imm_op_i = 0;
        top->en_i = 1;
    }
    void clockCycle(int cycles = 1)
    {
        for (int i = 0; i < cycles; i++)
        {
            top->clk_i = 0;
            top->eval();

            top->clk_i = 1;
            top->eval();

            top->clk_i = 0;
            top->eval();
        }
    }
};

TEST_F(FetchTestbench, Reset)
{
    top->rst_i = 1;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00000u);
    EXPECT_EQ(top->instr_o, 0x0FF00313u);
}

TEST_F(FetchTestbench, SequentialPC)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00004u);
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00008u);
}

TEST_F(FetchTestbench, TakenBackwardBranch)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    clockCycle(5);
    EXPECT_EQ(top->pc_o, 0xBFC00014u);
    top->pc_src_i = 1;
    top->imm_op_i = 0xFFFFFFF8u;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC0000Cu);
}

TEST_F(FetchTestbench, BranchNotTaken)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    clockCycle(5);
    top->pc_src_i = 0;
    top->imm_op_i = 0xFFFFFFF8u;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00018u);
}

TEST_F(FetchTestbench, ResetPriority)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    clockCycle(3);
    top->pc_src_i = 1;
    top->imm_op_i = 0xFFFFFFF8u;
    top->rst_i = 1;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00000u);
}

TEST_F(FetchTestbench, SynchronousReset)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    clockCycle(2);
    top->rst_i = 1;
    top->eval();
    EXPECT_EQ(top->pc_o, 0xBFC00008u);
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00000u);
}

TEST_F(FetchTestbench, InstructionRead)
{
    top->rst_i = 1;
    clockCycle();
    EXPECT_EQ(top->instr_o, 0x0FF00313u);
    top->rst_i = 0;
    top->clk_i = 0;
    top->eval();
    top->clk_i = 1;
    top->eval();
    EXPECT_EQ(top->pc_o, 0xBFC00004u);
    EXPECT_EQ(top->instr_o, 0x00000513u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
