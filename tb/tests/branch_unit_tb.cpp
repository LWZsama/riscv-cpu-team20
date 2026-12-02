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

TEST_F(BranchUnitTestbench, BEQ)
{
    top->flow_i = 4;            // BR_BEQ
    top->pc_i = 0xBFC00100u;
    top->imm_i = 0xFFFFFFF8u;   // -8

    // equal, branch should be taken
    top->rs1_value_i = 0xFFFFFFFFu;
    top->rs2_value_i = 0xFFFFFFFFu;

    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC000F8u);
    EXPECT_EQ(top->misaligned_o, 0);

    // not equal, branch should not be taken
    top->rs2_value_i = 0;

    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC00104u);
    EXPECT_EQ(top->misaligned_o, 0);
}

TEST_F(BranchUnitTestbench, BLT)
{
    top->pc_i = 0xBFC00100u;
    top->imm_i = 0xFFFFFFF8u;       // -8
    top->flow_i = 5;                // BR_BLT

    // -1 < 0, branch should be taken
    top->rs1_value_i = 0xFFFFFFFFu;
    top->rs2_value_i = 0;

    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC000F8u);
    EXPECT_EQ(top->misaligned_o, 0);

    // 0 < -1, branch should not be taken
    top->rs1_value_i = 0;
    top->rs2_value_i = 0xFFFFFFFFu;

    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC00104u);
    EXPECT_EQ(top->misaligned_o, 0);

    // equal operands, branch should not be taken
    top->rs1_value_i = 0xFFFFFFFFu;
    top->rs2_value_i = 0xFFFFFFFFu;
    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC00104u);
    EXPECT_EQ(top->misaligned_o, 0);
}

TEST_F(BranchUnitTestbench, BGE)
{
    top->pc_i = 0xBFC00100u;
    top->imm_i = 0xFFFFFFF8u;   // -8
    top->flow_i = 6;            // BR_BGE

    // -1 >= 0, branch should not be taken
    top->rs1_value_i = 0xFFFFFFFFu;
    top->rs2_value_i = 0;
    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC00104u);
    EXPECT_EQ(top->misaligned_o, 0);

    // -1 >= -1, branch should be taken
    top->rs2_value_i = 0xFFFFFFFFu;
    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC000F8u);
    EXPECT_EQ(top->misaligned_o, 0);

    // 0 >= -1, branch should be taken
    top->rs1_value_i = 0;
    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC000F8u);
    EXPECT_EQ(top->misaligned_o, 0);
}

TEST_F(BranchUnitTestbench, BLTU)
{
    top->pc_i = 0xBFC00100u;
    top->imm_i = 0xFFFFFFF8u;   // -8
    top->flow_i = 7;            // BR_BLTU

    // UINT32_MAX > 0, branch should not be taken
    top->rs1_value_i = 0xFFFFFFFFu;
    top->rs2_value_i = 0;
    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC00104u);
    EXPECT_EQ(top->misaligned_o, 0);

    // equal, branch should not be taken
    top->rs2_value_i = 0xFFFFFFFFu;
    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC00104u);
    EXPECT_EQ(top->misaligned_o, 0);

    // 0 < UINT32_MAX, branch should be taken
    top->rs1_value_i = 0;
    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC000F8u);
    EXPECT_EQ(top->misaligned_o, 0);
}

TEST_F(BranchUnitTestbench, BGEU)
{
    top->pc_i = 0xBFC00100u;
    top->imm_i = 0xFFFFFFF8u;   // -8
    top->flow_i = 8;            // BR_BGEU

    // UINT32_MAX >= 0, branch should be taken
    top->rs1_value_i = 0xFFFFFFFFu;
    top->rs2_value_i = 0;
    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC000F8u);
    EXPECT_EQ(top->misaligned_o, 0);

    // equal, branch should be taken
    top->rs2_value_i = 0xFFFFFFFFu;
    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC000F8u);
    EXPECT_EQ(top->misaligned_o, 0);

    // 0 < UINT32_MAX, branch should not be taken
    top->rs1_value_i = 0;
    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC00104u);
    EXPECT_EQ(top->misaligned_o, 0);

    // ignore a misaligned target when the branch is not taken
    top->imm_i = 2;
    top->eval();

    EXPECT_EQ(top->taken_o, 0);
    EXPECT_EQ(top->target_o, 0xBFC00104u);
    EXPECT_EQ(top->misaligned_o, 0);

    // report misaligned target when the branch is taken
    top->rs1_value_i = 0xFFFFFFFFu;
    top->eval();

    EXPECT_EQ(top->taken_o, 1);
    EXPECT_EQ(top->target_o, 0xBFC00102u);
    EXPECT_EQ(top->misaligned_o, 1);
}



int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
