#include "base_testbench.h"

class CacheBusTestbench : public BaseTestbench
{
protected:
    void initializeInputs() override
    {
        top->clk_i = 0;
        top->rst_i = 0;

        top->req_i = 0;
        top->we_i = 0;
        top->addr_i = 0;
        top->wdata_i = 0;
        top->wstrb_i = 0;

        top->ram_done_i = 0;
        top->ram_err_i = 0;
        top->ram_rdata_i = 0;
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

TEST_F(CacheBusTestbench, LineBaseRead)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->req_i = 1;
    top->addr_i = 0x1000Cu;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 0);
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1);
    EXPECT_EQ(top->ram_addr_o, 0x10000u);
}

TEST_F(CacheBusTestbench, ReadWaitsForRam)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->req_i = 1;
    top->addr_i = 0x1000Cu;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 0);
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1);
    EXPECT_EQ(top->ram_addr_o, 0x10000u);
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1);
    EXPECT_EQ(top->ram_addr_o, 0x10000u);

    top->ram_done_i = 1;
    top->eval();
    EXPECT_EQ(top->ram_addr_o, 0x10000u);
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1);
    EXPECT_EQ(top->ram_addr_o, 0x10004u);
}

TEST_F(CacheBusTestbench, ReturnsFourWordRefill)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->req_i = 1;
    top->addr_i = 0x1000Cu;
    top->eval();
    clockCycle();
    ASSERT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_addr_o, 0x10000u);

    top->ram_rdata_i = 0x11223344u;
    top->ram_done_i = 1;
    clockCycle();
    EXPECT_EQ(top->done_o, 0u);
    EXPECT_EQ(top->ram_addr_o, 0x10004u);

    top->ram_rdata_i = 0x55667788u;
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1);
    EXPECT_EQ(top->ram_addr_o, 0x10008u);
    EXPECT_EQ(top->done_o, 0);

    top->ram_rdata_i = 0x99AABBCCu;
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_addr_o, 0x1000Cu);
    EXPECT_EQ(top->done_o, 0u);

    top->ram_rdata_i = 0xDDEEFF00u;
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 0u);
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->line_o[0], 0x11223344u);
    EXPECT_EQ(top->line_o[1], 0x55667788u);
    EXPECT_EQ(top->line_o[2], 0x99AABBCCu);
    EXPECT_EQ(top->line_o[3], 0xDDEEFF00u);

    top->ram_done_i = 0;
    clockCycle();
    EXPECT_EQ(top->done_o, 0u);
    EXPECT_EQ(top->ram_req_o, 0u);
}

TEST_F(CacheBusTestbench, PartialWriteStall)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;

    // store 0x5A in byte lane 1 of the word at 0x10000
    top->req_i = 1;
    top->we_i = 1;
    top->addr_i = 0x10000u;
    top->wdata_i = 0x00005A00u;
    top->wstrb_i = 0x2u;
    top->eval();

    ASSERT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_we_o, 1u);
    EXPECT_EQ(top->ram_addr_o, 0x10000u);
    EXPECT_EQ(top->ram_wdata_o, 0x00005A00u);
    EXPECT_EQ(top->ram_wstrb_o, 0x2u);
    EXPECT_EQ(top->done_o, 0u);

    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_we_o, 1u);
    EXPECT_EQ(top->ram_addr_o, 0x10000u);
    EXPECT_EQ(top->ram_wdata_o, 0x00005A00u);
    EXPECT_EQ(top->ram_wstrb_o, 0x2u);
    EXPECT_EQ(top->done_o, 0u);

    top->ram_done_i = 1;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->line_o[0], 0u);
    clockCycle();
}

TEST_F(CacheBusTestbench, RepeatedIdenticalWrite)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->req_i = 1;
    top->we_i = 1;
    top->addr_i = 0x10000u;
    top->wdata_i = 0x00005A00u;
    top->wstrb_i = 0x2u;
    top->ram_done_i = 1;
    top->eval();

    ASSERT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_we_o, 1u);
    EXPECT_EQ(top->done_o, 1u);
    clockCycle();

    // request fields unchanged in second store
    top->ram_done_i = 0;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->done_o, 0u);
    clockCycle();

    top->ram_done_i = 1;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_we_o, 1u);
    EXPECT_EQ(top->ram_addr_o, 0x10000u);
    EXPECT_EQ(top->ram_wdata_o, 0x00005A00u);
    EXPECT_EQ(top->ram_wstrb_o, 0x2u);
    EXPECT_EQ(top->done_o, 1u);
    clockCycle();

    top->req_i = 0;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 0u);
    EXPECT_EQ(top->done_o, 0u);
}

TEST_F(CacheBusTestbench, ReportsRefillError)
{

    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->req_i = 1;
    top->we_i = 0;
    top->addr_i = 0x1000Cu;
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1);
    EXPECT_EQ(top->ram_addr_o, 0x10000u);

    top->ram_rdata_i = 0x11223344u;
    top->ram_done_i = 1;
    clockCycle();
    ASSERT_EQ(top->ram_addr_o, 0x10004u);

    // fail second read after buffering one word to check no partial line is returned
    top->ram_err_i = 1;
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 0);
    EXPECT_EQ(top->done_o, 1);
    EXPECT_EQ(top->err_o, 1);
    EXPECT_EQ(top->line_o[0], 0);
    EXPECT_EQ(top->line_o[1], 0);
    EXPECT_EQ(top->line_o[2], 0);
    EXPECT_EQ(top->line_o[3], 0);

    top->ram_done_i = 0;
    top->ram_err_i = 0;
    clockCycle();
    EXPECT_EQ(top->done_o, 0);
    EXPECT_EQ(top->err_o, 0);

    top->addr_i = 0x1110Cu;
    clockCycle();
    ASSERT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_addr_o, 0x11100u);

    top->ram_rdata_i = 0x12423984u;
    top->ram_done_i = 1;
    clockCycle();
    EXPECT_EQ(top->done_o, 0u);
    EXPECT_EQ(top->ram_addr_o, 0x11104u);
    EXPECT_EQ(top->ram_req_o, 1u);

    top->ram_rdata_i = 0x99AABBCCu;
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_addr_o, 0x11108u);
    EXPECT_EQ(top->done_o, 0u);

    top->ram_rdata_i = 0x21784274u;
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->ram_addr_o, 0x1110Cu);
    EXPECT_EQ(top->done_o, 0u);

    top->ram_rdata_i = 0x32874124u;
    clockCycle();
    EXPECT_EQ(top->ram_req_o, 0u);
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->line_o[0], 0x12423984u);
    EXPECT_EQ(top->line_o[1], 0x99AABBCCu);
    EXPECT_EQ(top->line_o[2], 0x21784274u);
    EXPECT_EQ(top->line_o[3], 0x32874124u);
}

TEST_F(CacheBusTestbench, ReportsStoreError)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;

    // store 0x5A in byte lane 1 of the word at 0x10000
    top->req_i = 1;
    top->we_i = 1;
    top->ram_err_i = 1;
    top->ram_done_i = 0;
    top->addr_i = 0x10000u;
    top->wdata_i = 0x00005A00u;
    top->wstrb_i = 0x2u;
    top->eval();
    ASSERT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->done_o, 0);
    EXPECT_EQ(top->err_o, 0);

    top->ram_done_i = 1;
    top->eval();
    EXPECT_EQ(top->err_o, 1u);
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->line_o[0], 0);
    EXPECT_EQ(top->line_o[1], 0);
    EXPECT_EQ(top->line_o[2], 0);
    EXPECT_EQ(top->line_o[3], 0);
}

TEST_F(CacheBusTestbench, CancelsPendingStoreOnReset)
{
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;

    // store 0x5A in byte lane 1 of the word at 0x10000
    top->req_i = 1;
    top->we_i = 1;
    top->ram_err_i = 0;
    top->ram_done_i = 0;
    top->addr_i = 0x10000u;
    top->wdata_i = 0x00005A00u;
    top->wstrb_i = 0x2u;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 1u);
    EXPECT_EQ(top->done_o, 0u);

    clockCycle();
    top->rst_i = 1;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 0u);
    EXPECT_EQ(top->done_o, 0u);
    EXPECT_EQ(top->err_o, 0u);

    clockCycle();
    top->req_i = 0;
    top->rst_i = 0;
    top->eval();
    EXPECT_EQ(top->ram_req_o, 0u);
    EXPECT_EQ(top->done_o, 0u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
