#include "cpu_testbench.h"
#include <vector>

unsigned int ticks = 0;

class F1Testbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/f1.S";
    }
};

TEST_F(F1Testbench, LightsOffAtStart)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto startPC = symbolPC("_start");
    bool sawStart = false;

    constexpr int CYCLES = 8;

    for (int cycle = 0; cycle < CYCLES; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid() && retirePC() == startPC)
        {
            EXPECT_EQ(top->a0, 0);
            sawStart = true;
            break;
        }
    }
    EXPECT_TRUE(sawStart) << "did not see start symbol retire within " << CYCLES << " cycles";
}

TEST_F(F1Testbench, RunsTwoLightSequences)
{
    top->rst = 1;
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto waitPressPC = symbolPC("wait_press");
    bool reachedWaitPress = false;

    for (int cycle = 0; cycle < 32; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid() && retirePC() == waitPressPC)
        {
            reachedWaitPress = true;
            break;
        }
    }
    ASSERT_TRUE(reachedWaitPress) << "did not reach wait_press symbol within 32 cycles";

    top->trigger = 1;
    std::vector<uint32_t> observed{top->a0};
    const auto delayDecPC = symbolPC("delay_dec");
    unsigned delayCount = 0;
    for (int cycle = 0; cycle < 1000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (top->a0 == 0xFFu && retireValid() && retirePC() == delayDecPC)
        {
            ++delayCount;
        }
        if (top->a0 != observed.back())
        {
            observed.push_back(top->a0);

            if (top->a0 == 0u)
            {
                break;
            }
        }
    }
    EXPECT_EQ(delayCount, 15u) << "expected 15 delay_dec retires while all lights were on";
    const std::vector<uint32_t> expected{0x00u, 0x01u, 0x03u, 0x07u, 0x0Fu, 0x1Fu, 0x3Fu, 0x7Fu, 0xFFu, 0x00u};
    ASSERT_EQ(observed, expected) << "observed light sequence does not match expected";
    for (int cycle = 0; cycle < 32; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());
        ASSERT_EQ(top->a0, 0x00u) << "expected lights to remain off after sequence completed";
    }

    top->trigger = 0;
    reachedWaitPress = false;
    for (int cycle = 0; cycle < 32; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid() && retirePC() == waitPressPC)
        {
            reachedWaitPress = true;
            break;
        }
    }
    ASSERT_TRUE(reachedWaitPress) << "did not reach wait_press symbol within 32 cycles";

    top->trigger = 1;
    std::vector<uint32_t> observed2{top->a0};
    unsigned delayCount2 = 0;
    for (int cycle = 0; cycle < 1000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (top->a0 == 0xFFu && retireValid() && retirePC() == delayDecPC)
        {
            ++delayCount2;
        }
        if (top->a0 != observed2.back())
        {
            observed2.push_back(top->a0);

            if (top->a0 == 0u)
            {
                break;
            }
        }
    }
    EXPECT_EQ(delayCount2, 16u) << "expected 16 delay_dec retires while all lights were on";
    EXPECT_EQ(observed2, expected) << "observed light sequence does not match expected";
}

TEST_F(F1Testbench, RestartsAfterReset)
{
    top->rst = 1;
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto waitPressPC = symbolPC("wait_press");
    bool reachedWaitPress = false;

    for (int cycle = 0; cycle < 32; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid() && retirePC() == waitPressPC)
        {
            reachedWaitPress = true;
            break;
        }
    }
    ASSERT_TRUE(reachedWaitPress) << "did not reach wait_press symbol within 32 cycles";

    top->trigger = 1;
    const auto delayDecPC = symbolPC("delay_dec");
    bool reachedFinalDelay = false;
    for (int cycle = 0; cycle < 1000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (top->a0 == 0xFFu && retireValid() && retirePC() == delayDecPC)
        {
            reachedFinalDelay = true;
            break;
        }
    }
    ASSERT_TRUE(reachedFinalDelay) << "did not reach final delay_dec retire within 1000 cycles";
    top->trigger = 0;
    top->rst = 1;
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    EXPECT_EQ(top->a0, 0x00u) << "expected lights to be off after reset";

    top->rst = 0;
    reachedWaitPress = false;
    for (int cycle = 0; cycle < 32; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid() && retirePC() == waitPressPC)
        {
            reachedWaitPress = true;
            break;
        }
    }
    ASSERT_TRUE(reachedWaitPress) << "did not reach wait_press symbol within 32 cycles";
    top->trigger = 1;

    std::vector<uint32_t> observed{top->a0};
    unsigned delayCount = 0;
    for (int cycle = 0; cycle < 1000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (top->a0 == 0xFFu && retireValid() && retirePC() == delayDecPC)
        {
            ++delayCount;
        }
        if (top->a0 != observed.back())
        {
            observed.push_back(top->a0);

            if (top->a0 == 0u)
            {
                break;
            }
        }
    }
    const std::vector<uint32_t> expected{0x00u, 0x01u, 0x03u, 0x07u, 0x0Fu, 0x1Fu, 0x3Fu, 0x7Fu, 0xFFu, 0x00u};
    ASSERT_EQ(observed, expected) << "observed light sequence does not match expected";
    EXPECT_EQ(delayCount, 15u) << "expected 15 delay_dec retires while all lights were on";
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    auto res = RUN_ALL_TESTS();
    return res;
}
