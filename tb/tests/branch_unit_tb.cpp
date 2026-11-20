#include "base_testbench.h"

class BranchUnitTestbench : public BaseTestbench
{
    protected:
        void initializeInputs() override
        {
            top->pc_i = 0;
            top->rs1_value_i = 0;
            top->rs2_value_i = 0;
            top->imm_i = 0;
            top->flow_i = 0;
        }
};

TEST_F(BranchUnitTestbench, BNETaken)
{
    top->flow_i = 1;
    top->pc_i = 0xBFC00008u;
    top->imm_i = 0xFFFFFFF8u;

    top->rs1_value_i = 1;
    top->rs2_value_i = 7;

    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC00000u);
    EXPECT_EQ(top->misaligned_o, 0);
}

TEST_F(BranchUnitTestbench, BNENotTaken)
{
    top->flow_i = 1;
    top->pc_i = 0xBFC00008u;
    top->imm_i = 2; // PC + imm = 0xBFC0000A will be misaligned if branch taknen

    top->rs1_value_i = 7;
    top->rs2_value_i = 7;

    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC0000Cu);
    EXPECT_EQ(top->misaligned_o, 0);    // no misalign, cuz branch not taken
}

TEST_F(BranchUnitTestbench, BNETakenMisaligned)
{
    top->flow_i = 1;
    top->pc_i = 0xBFC00008u;
    top->imm_i = 2;

    top->rs1_value_i = 1;
    top->rs2_value_i = 7;

    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC0000Au);
    EXPECT_EQ(top->misaligned_o, 1);    // branch taken, so misaligned
}

TEST_F(BranchUnitTestbench, SequentialFlow)
{
    top->flow_i = 0;    // BR_NONE
    top->pc_i = 0xBFC00008u;
    top->imm_i = 2u;

    top->rs1_value_i = 1;
    top->rs2_value_i = 7;

    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC0000Cu);
    EXPECT_EQ(top->misaligned_o, 0);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
