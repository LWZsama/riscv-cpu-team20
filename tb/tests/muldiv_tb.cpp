#include "base_testbench.h"
#include <cstdint>

unsigned int ticks = 0;

class MulDivTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->a_i = 0;
        top->b_i = 0;
        top->op_i = 0;
    }
};

TEST_F(MulDivTestbench, UnsignedMultiply)
{
    top->a_i = 0xFFFFFFF9u;
    top->b_i = 0xFFFFFFFDu;

    // MUL
    top->op_i = 0;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000015u);

    // MULHU
    top->op_i = 3;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFF6u);
}

TEST_F(MulDivTestbench, SignedHighMultiply)
{
    top->a_i = 0xFFFFFFF9u;
    top->b_i = 0xFFFFFFFDu;

    // MULH
    top->op_i = 1;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000000u);

    // MULHSU
    top->op_i = 2;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFF9u);

    // MULH with a negative product
    top->b_i = 3u;
    top->op_i = 1;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFFFu);
}

TEST_F(MulDivTestbench, Division)
{
    // negative operands
    top->a_i = 0xFFFFFFF9u;
    top->b_i = 0xFFFFFFFDu;

    top->op_i = 4;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000002u);

    top->op_i = 5;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000000u);

    // negative dividend
    top->a_i = 0xFFFFFFF9u;
    top->b_i = 3u;

    top->op_i = 4;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFFEu);

    top->op_i = 5;
    top->eval();
    EXPECT_EQ(top->result_o, 0x55555553u);

    // division by zero
    top->a_i = 37u;
    top->b_i = 0u;

    top->op_i = 4;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFFFu);

    top->op_i = 5;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFFFu);

    // signed overflow
    top->a_i = 0x80000000u;
    top->b_i = 0xFFFFFFFFu;

    top->op_i = 4;
    top->eval();
    EXPECT_EQ(top->result_o, 0x80000000u);

    top->op_i = 5;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000000u);
}

TEST_F(MulDivTestbench, Remainder)
{
    // negative operands
    top->a_i = 0xFFFFFFF9u;
    top->b_i = 0xFFFFFFFDu;

    top->op_i = 6;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFFFu);

    top->op_i = 7;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFF9u);

    // negative dividend
    top->a_i = 0xFFFFFFF9u;
    top->b_i = 3u;

    top->op_i = 6;
    top->eval();
    EXPECT_EQ(top->result_o, 0xFFFFFFFFu);

    top->op_i = 7;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000000u);

    // division by zero
    top->a_i = 37u;
    top->b_i = 0u;

    top->op_i = 6;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000025u);

    top->op_i = 7;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000025u);

    // signed overflow
    top->a_i = 0x80000000u;
    top->b_i = 0xFFFFFFFFu;

    top->op_i = 6;
    top->eval();
    EXPECT_EQ(top->result_o, 0x00000000u);

    top->op_i = 7;
    top->eval();
    EXPECT_EQ(top->result_o, 0x80000000u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
