#include "base_testbench.h"

class PCTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->clk_i = 0;
        top->rst_i = 0;
        top->en_i = 0;
        top->pc_next_i = 0;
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

// if rst_i and en_i are both 1, should do reset
TEST_F(PCTestbench, ResetPriority)
{
    top->rst_i = 1;
    top->en_i = 1;
    top->pc_next_i = 0xBFC00004u;

    clockCycle(2);

    EXPECT_EQ(top->pc_o, 0xBFC00000u);
}

TEST_F(PCTestbench, UpdateAndHold)
{
    top->rst_i = 1;
    clockCycle(2);
    EXPECT_EQ(top->pc_o, 0xBFC00000u);

    top->rst_i = 0;

    // 1. enable: update PC
    top->en_i = 1;
    top->pc_next_i = 0xBFC00004u;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00004u);

    // 2. not enable: no update even if pc_next_i changes
    top->en_i = 0;
    top->pc_next_i = 0xBFC00008u;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00004u);

    // re-enable: should see pc_o changes
    top->en_i = 1;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00008u);
}

// reset should be synchronous, not asynchronous
TEST_F(PCTestbench, SynchronousReset)
{
    // pc != reset value
    top->rst_i = 1;
    clockCycle(2);

    top->rst_i = 0;
    top->en_i = 1;
    top->pc_next_i = 0xBFC00004u;
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00004u);

    // no clk posedge, should have no reset even if rst_i = 1
    top->rst_i = 1;
    top->eval();
    EXPECT_EQ(top->pc_o, 0xBFC00004u);

    // with clk posedge, should reset
    clockCycle();
    EXPECT_EQ(top->pc_o, 0xBFC00000u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
