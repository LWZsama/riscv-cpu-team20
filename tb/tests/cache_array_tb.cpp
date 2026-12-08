#include "base_testbench.h"

class CacheArrayTestbench : public BaseTestbench
{
protected:
    void initializeInputs() override
    {
        top->clk_i = 0;
        top->rst_i = 1;
        top->addr_i = 0;
        top->touch_i = 0;
        top->store_i = 0;
        top->install_i = 0;
        top->wdata_i = 0;
        top->wstrb_i = 0;
        top->line_i[0] = 0x11223344u;
        top->line_i[1] = 0x55667788u;
        top->line_i[2] = 0x99AABBCCu;
        top->line_i[3] = 0xDDEEFF00u;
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

    void installLine(uint32_t addr)
    {
        top->addr_i = addr;
        top->install_i = 1;
        clockCycle();
        top->install_i = 0;
    }
};

TEST_F(CacheArrayTestbench, ReadsInstalledWords)
{
    top->addr_i = 0x100Cu;
    top->eval();
    EXPECT_EQ(top->hit_o, 0u);
    EXPECT_EQ(top->word_o, 0u);

    installLine(0x100Cu);
    const uint32_t expected[] = {0x11223344u, 0x55667788u, 0x99AABBCCu, 0xDDEEFF00u};
    for (unsigned i = 0; i < 4; i++){
        top->addr_i = 0x1000u + 4u * i;
        top->eval();
        EXPECT_EQ(top->hit_o, 1u);
        EXPECT_EQ(top->word_o, expected[i]);
    }

    top->addr_i = 0x1400u;
    top->eval();
    EXPECT_EQ(top->hit_o, 0u); 
    EXPECT_EQ(top->word_o, 0u);
}

TEST_F(CacheArrayTestbench, ReplacesLeastRecentlyUsedWay)
{
    installLine(0x1000u);
    top->line_i[0] = 0x12345678u;
    installLine(0x1800u);
    ASSERT_EQ(top->hit_o, 1u);
    EXPECT_EQ(top->word_o, 0x12345678u);

    top->addr_i = 0x1000u;
    top->eval();
    ASSERT_EQ(top->hit_o, 1u); 
    EXPECT_EQ(top->word_o, 0x11223344u);
    top->touch_i = 1;
    clockCycle(); 
    top->touch_i = 0;

    top->line_i[0] = 0xABCDEF01u;
    installLine(0x2000u);
    EXPECT_EQ(top->hit_o, 1u);
    EXPECT_EQ(top->word_o, 0xABCDEF01u);

    top->addr_i = 0x1000u;
    top->eval();
    EXPECT_EQ(top->hit_o, 1u);
    EXPECT_EQ(top->word_o, 0x11223344u);

    top->addr_i = 0x1800u;
    top->eval();
    EXPECT_EQ(top->hit_o, 0u);
    EXPECT_EQ(top->word_o, 0u);
}

TEST_F(CacheArrayTestbench, StoresSelectedByteOnHit)
{
    installLine(0x1000u);
    installLine(0x1800u);

    top->addr_i = 0x1000u;
    top->wstrb_i = 0x2u;
    top->wdata_i = 0x0000A500u;
    top->store_i = 1;
    clockCycle();
    EXPECT_EQ(top->hit_o, 1u);
    EXPECT_EQ(top->word_o, 0x1122A544u);

    top->addr_i = 0x2000u;
    clockCycle();
    EXPECT_EQ(top->hit_o, 0u);
    top->store_i = 0;

    installLine(0x2000u);
    top->addr_i = 0x1800u;
    top->eval();
    EXPECT_EQ(top->hit_o, 0u);

    top->addr_i = 0x1004u;
    top->eval(); 
    EXPECT_EQ(top->hit_o, 1u);
    EXPECT_EQ(top->word_o, 0x55667788u);
}

TEST_F(CacheArrayTestbench, ResetClearsBothWays)
{
    installLine(0x1000u);
    installLine(0x1800u);

    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->eval();
    EXPECT_EQ(top->hit_o, 0u);
    EXPECT_EQ(top->word_o, 0u);

    top->addr_i = 0x1000u;
    top->eval();
    EXPECT_EQ(top->hit_o, 0u);
    EXPECT_EQ(top->word_o, 0u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
