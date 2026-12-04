#include "base_testbench.h"
#include <cstdint>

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

TEST_F(AluTestbench, AllOperationsWithSharedOperands)
{
    top->src_a_i = 0x80000005u;
    top->src_b_i = 0x00000021u;

    const std::uint32_t expected[] = {
        0x80000026u, 0x7fffffe4u, 0x00000001u, 0x80000025u,
        0x80000024u, 0x0000000au, 0x40000002u, 0xc0000002u,
        0x00000001u, 0x00000000u
    };

    for (unsigned op = 0; op < 10; ++op)
    {
        top->op_i = op;
        top->eval();
        EXPECT_EQ(top->result_o, expected[op]) << "ALU operation " << op;
    }
}

TEST_F(AluTestbench, BitwiseAndShiftBoundaries)
{
    top->src_a_i = 0xffff00ffu;
    top->src_b_i = 0xffffff80u;
    top->op_i = 2;
    top->eval();
    EXPECT_EQ(top->result_o, 0xffff0080u);

    top->src_a_i = 0x80000000u;
    top->src_b_i = 0x80000001u;
    top->op_i = 4;
    top->eval();
    EXPECT_EQ(top->result_o, 1u);

    top->src_a_i = 0x80000000u;
    top->op_i = 6;
    const unsigned shifts[] = {0u, 1u, 31u};
    const std::uint32_t results[] = {0x80000000u, 0x40000000u, 1u};
    for (unsigned i = 0; i < 3; ++i)
    {
        top->src_b_i = shifts[i];
        top->eval();
        EXPECT_EQ(top->result_o, results[i]);
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
