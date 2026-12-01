#include "base_testbench.h"

unsigned int ticks = 0;

class RegFileTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->clk_i = 0;
        top->rst_i = 1;
        top->reg_write_i = 0;
        top->a1_i = 0;
        top->a2_i = 0;
        top->a3_i = 0;
        top->wd3_i = 0;
        clockCycle();
        clockCycle();
        top->rst_i = 0;
    }

    void clockCycle()
    {
        top->clk_i = 0;
        top->eval();
        top->clk_i = 1;
        top->eval();
        top->clk_i = 0;
        top->eval();
    }
};

TEST_F(RegFileTestbench, WriteAndReadBothPorts)
{
    top->reg_write_i = 1;
    top->a3_i = 1;
    top->wd3_i = 0x12345678u;
    clockCycle();

    top->a3_i = 2;
    top->wd3_i = 0xabcdef01u;
    clockCycle();

    top->a1_i = 1;
    top->a2_i = 2;
    top->eval();
    EXPECT_EQ(top->rd1_o, 0x12345678u);
    EXPECT_EQ(top->rd2_o, 0xabcdef01u);

    top->a1_i = 2;
    top->a2_i = 1;
    top->eval();
    EXPECT_EQ(top->rd1_o, 0xabcdef01u);
    EXPECT_EQ(top->rd2_o, 0x12345678u);
}

TEST_F(RegFileTestbench, WriteRequiresClockEdgeAndEnable)
{
    top->a1_i = 3;
    top->a3_i = 3;
    top->wd3_i = 42;
    top->reg_write_i = 1;
    top->eval();
    EXPECT_EQ(top->rd1_o, 0u);

    clockCycle();
    EXPECT_EQ(top->rd1_o, 42u);

    top->reg_write_i = 0;
    top->wd3_i = 99;
    clockCycle();
    EXPECT_EQ(top->rd1_o, 42u);
}

TEST_F(RegFileTestbench, RegisterZeroAlwaysReadsZero)
{
    top->reg_write_i = 1;
    top->a3_i = 0;
    top->wd3_i = 0xffffffffu;
    clockCycle();

    top->a1_i = 0;
    top->a2_i = 0;
    top->eval();
    EXPECT_EQ(top->rd1_o, 0u);
    EXPECT_EQ(top->rd2_o, 0u);
}

TEST_F(RegFileTestbench, A0OutputShowsRegisterTen)
{
    top->reg_write_i = 1;
    top->a3_i = 10;
    top->wd3_i = 123;
    clockCycle();
    EXPECT_EQ(top->a0_o, 123u);

    top->a3_i = 11;
    top->wd3_i = 456;
    clockCycle();
    EXPECT_EQ(top->a0_o, 123u);

    top->a1_i = 10;
    top->eval();
    EXPECT_EQ(top->rd1_o, 123u);
}

TEST_F(RegFileTestbench, ResetIsSynchronousAndOverridesWrite)
{
    top->reg_write_i = 1;
    top->a3_i = 10;
    top->wd3_i = 123;
    clockCycle();

    top->a1_i = 10;
    top->rst_i = 1;
    top->wd3_i = 456;
    top->eval();
    EXPECT_EQ(top->rd1_o, 123u);
    EXPECT_EQ(top->a0_o, 123u);

    clockCycle();
    EXPECT_EQ(top->rd1_o, 0u);
    EXPECT_EQ(top->a0_o, 0u);
}

TEST_F(RegFileTestbench, AllRegistersReadBackAndClearOnReset)
{
    top->reg_write_i = 1;
    for (unsigned i = 1; i < 32; i++){
        top->a3_i = i;
        top->wd3_i = 0x12340000u + i;
        clockCycle();
    }

    top->reg_write_i = 0;
    
    for (unsigned i = 1; i < 32; i++){
        const unsigned second = 32 - i;
        top->a1_i = i;
        top->a2_i = second;
        top->eval();

        EXPECT_EQ(top->rd1_o, 0x12340000u + i) << "First read port, x" << i;
        EXPECT_EQ(top->rd2_o, 0x12340000u + second) << "Second read port, x" << second;
    }

    top->rst_i = 1;
    clockCycle();
    clockCycle();
    top->rst_i = 0;

    for (unsigned i = 0; i < 32; i++){
        top->a1_i = i;
        top->a2_i = i;
        top->eval();

        EXPECT_EQ(top->rd1_o, 0u) << "First read port, x" << i;
        EXPECT_EQ(top->rd2_o, 0u) << "Second read port, x" << i;
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
