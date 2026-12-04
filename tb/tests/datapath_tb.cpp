#include "base_testbench.h"
#include <cstdint>

unsigned int ticks = 0;

class DatapathTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->pc_i = 0;
        top->rs1_value_i = 0;
        top->rs2_value_i = 0;
        top->imm_i = 0;
        top->load_value_i = 0;
        top->src_a_pc_i = 0;
        top->src_b_imm_i = 0;
        top->alu_op_i = 0;
        top->wb_sel_i = 0;
    }
};

TEST_F(DatapathTestbench, AddRegisterOperands)
{
    top->wb_sel_i = 1;

    top->rs1_value_i = 5;
    top->rs2_value_i = 7;
    top->eval();
    EXPECT_EQ(top->alu_result_o, 12u);
    EXPECT_EQ(top->wb_value_o, 12u);

    top->rs2_value_i = 0xffffffffu;
    top->eval();
    EXPECT_EQ(top->alu_result_o, 4u);

    top->rs1_value_i = 0xffffffffu;
    top->rs2_value_i = 1;
    top->eval();
    EXPECT_EQ(top->alu_result_o, 0u);

    top->rs1_value_i = 0x7fffffffu;
    top->eval();
    EXPECT_EQ(top->alu_result_o, 0x80000000u);
}

TEST_F(DatapathTestbench, SelectAluOperands)
{
    top->pc_i = 40;
    top->rs1_value_i = 5;
    top->rs2_value_i = 7;
    top->imm_i = 2;
    top->wb_sel_i = 1;

    top->eval();
    EXPECT_EQ(top->alu_result_o, 12u);

    top->src_b_imm_i = 1;
    top->eval();
    EXPECT_EQ(top->alu_result_o, 7u);

    top->src_a_pc_i = 1;
    top->eval();
    EXPECT_EQ(top->alu_result_o, 42u);
    EXPECT_EQ(top->wb_value_o, 42u);

    top->src_b_imm_i = 0;
    top->eval();
    EXPECT_EQ(top->alu_result_o, 47u);
}

TEST_F(DatapathTestbench, SelectWritebackValue)
{
    top->pc_i = 40;
    top->rs1_value_i = 5;
    top->rs2_value_i = 6;
    top->imm_i = 22;
    top->load_value_i = 33;

    top->wb_sel_i = 1;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 11u);

    top->wb_sel_i = 2;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 22u);

    top->wb_sel_i = 3;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 33u);

    top->wb_sel_i = 4;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 44u);

    top->wb_sel_i = 0;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 0u);

    top->wb_sel_i = 7;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 0u);
    EXPECT_EQ(top->alu_result_o, 11u);
}

TEST_F(DatapathTestbench, UnknownAluOperation)
{
    top->rs1_value_i = 5;
    top->rs2_value_i = 7;
    top->alu_op_i = 15;
    top->wb_sel_i = 1;
    top->eval();

    EXPECT_EQ(top->alu_result_o, 0u);
    EXPECT_EQ(top->wb_value_o, 0u);
}

TEST_F(DatapathTestbench, AuipcUsesPcAndUpperImmediate)
{
    top->pc_i = 0xBFC00014u;
    top->rs1_value_i = 5;
    top->rs2_value_i = 7;
    top->imm_i = 0xffffe000u;
    top->src_a_pc_i = 1;
    top->src_b_imm_i = 1;
    top->alu_op_i = 0;
    top->wb_sel_i = 1;
    top->eval();

    EXPECT_EQ(top->alu_result_o, 0xbfbfe014u);
    EXPECT_EQ(top->wb_value_o, 0xbfbfe014u);
}

TEST_F(DatapathTestbench, ImmediateAluAndShiftBoundaries)
{
    top->rs1_value_i = 0x80000005u;
    top->imm_i = 0xffffffffu;
    top->src_b_imm_i = 1;
    top->wb_sel_i = 1;

    const unsigned operations[] = {0u, 8u, 9u, 4u, 3u, 2u};
    const std::uint32_t expected[] = {
        0x80000004u, 1u, 1u, 0x7ffffffau, 0xffffffffu, 0x80000005u
    };
    for (unsigned i = 0; i < 6; ++i)
    {
        top->alu_op_i = operations[i];
        top->eval();
        EXPECT_EQ(top->wb_value_o, expected[i]);
    }

    top->imm_i = 0;
    top->alu_op_i = 5;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 0x80000005u);

    top->imm_i = 31;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 0x80000000u);

    top->alu_op_i = 6;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 1u);

    top->alu_op_i = 7;
    top->eval();
    EXPECT_EQ(top->wb_value_o, 0xffffffffu);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
