#include "base_testbench.h"

unsigned int ticks = 0;

class AluTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->src_a_i = 0;
        top->src_b_i = 0;
        top->op_i = 0;
    }
};

TEST_F(AluTestbench, AddAndSubtract)
{
    top->src_a_i = 5;
    top->src_b_i = 7;
    top->op_i = 0;
    top->eval();
    EXPECT_EQ(top->result_o, 12u);

    top->src_a_i = 0xffffffffu;
    top->src_b_i = 1;
    top->eval();
    EXPECT_EQ(top->result_o, 0u);

    top->src_a_i = 7;
    top->src_b_i = 5;
    top->op_i = 1;
    top->eval();
    EXPECT_EQ(top->result_o, 2u);

    top->src_a_i = 0;
    top->src_b_i = 1;
    top->eval();
    EXPECT_EQ(top->result_o, 0xffffffffu);
}

TEST_F(AluTestbench, BitwiseOperations)
{
    top->src_a_i = 0x0f0f0000u;
    top->src_b_i = 0x00ff00ffu;

    top->op_i = 2;
    top->eval();
    EXPECT_EQ(top->result_o, 0x000f0000u);

    top->op_i = 3;
    top->eval();
    EXPECT_EQ(top->result_o, 0x0fff00ffu);

    top->op_i = 4;
    top->eval();
    EXPECT_EQ(top->result_o, 0x0ff000ffu);
}

TEST_F(AluTestbench, ShiftOperations)
{
    top->src_a_i = 1;
    top->src_b_i = 31;
    top->op_i = 5;
    top->eval();
    EXPECT_EQ(top->result_o, 0x80000000u);

    top->src_b_i = 33;
    top->eval();
    EXPECT_EQ(top->result_o, 2u);

    top->src_a_i = 0x80000000u;
    top->src_b_i = 1;
    top->op_i = 6;
    top->eval();
    EXPECT_EQ(top->result_o, 0x40000000u);

    top->op_i = 7;
    top->eval();
    EXPECT_EQ(top->result_o, 0xc0000000u);
}

TEST_F(AluTestbench, SignedAndUnsignedComparison)
{
    top->src_a_i = 0xffffffffu;
    top->src_b_i = 1;

    top->op_i = 8;
    top->eval();
    EXPECT_EQ(top->result_o, 1u);

    top->op_i = 9;
    top->eval();
    EXPECT_EQ(top->result_o, 0u);

    top->src_a_i = 1;
    top->src_b_i = 1;
    top->op_i = 8;
    top->eval();
    EXPECT_EQ(top->result_o, 0u);
}

TEST_F(AluTestbench, UnknownOperationReturnsZero)
{
    top->src_a_i = 5;
    top->src_b_i = 7;
    top->op_i = 15;
    top->eval();
    EXPECT_EQ(top->result_o, 0u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
